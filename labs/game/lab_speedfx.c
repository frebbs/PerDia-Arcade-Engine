/* =============================================================================
 * game/lab_speedfx.c: the SPEED FX lab (see lab_speedfx.h)
 *
 * The rules (start, update) move one ship: the throttle sets the speed it
 * eases to, A and D slide it, and FIRE runs a jump through four phases:
 *   CRUISE  flying; FIRE starts the spool
 *   SPOOL   SPOOL_TIME seconds of the drive filling (speedfx3_draw_spool)
 *   TRAVEL  TRAVEL_TIME seconds in the tunnel (speedfx3_draw_jump); at the end
 *           the ship is somewhere else: 'cell0' moves on by JUMP_CELLS rows
 *   ARRIVE  ARRIVE_TIME seconds of a fading flash, then cruising again
 * The view the speed wants (speedfx3_fov), and a kick wider in the tunnel,
 * is eased every tick in a SpeedFx3Fov: the drawing only blends its two
 * last values.
 *
 * The drawing builds a rolling camera (View3R) behind the ship each frame,
 * and draws in that frame of the field (z within 1024 cells): the stars,
 * the markers (hashed from their cells, nothing stored), the dust, the
 * ship, then the spool or the tunnel over everything, and the numbers.
 * ============================================================================= */

#include "game/lab_speedfx.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/hash.h"
#include "core/math.h"
#include "render/font.h"
#include "render3d/clip3d.h"
#include "render3d/orient3d.h"
#include "render3d/sky3d.h"

/* The lab's numbers: metres, seconds and radians. */
static const float MIN_SPEED    = 15.0f;    /* the speed at a closed throttle */
static const float TOP_SPEED    = 420.0f;   /* at a full throttle: also where the view is widest */
static const float THROTTLE_RATE = 0.45f;   /* throttle a second while W or S is held */
static const float SPEED_RATE   = 1.2f;     /* how fast the speed eases to the throttle's (a share a second) */
static const float SLIDE_SPEED  = 40.0f;    /* the slide at a full push, metres a second */
static const float SLIDE_RATE   = 4.0f;     /* how fast the slide follows the push */
static const float SLIDE_LIMIT  = 120.0f;   /* how far east or west the ship may go */
static const float BANK_PER_SLIDE = 0.012f; /* radians of bank for each metre a second of slide */
static const float BASE_FOV     = 1.15f;    /* the view at a standstill, radians across the screen */
static const float EXTRA_FOV    = 0.55f;    /* how much wider at the top speed */
static const float SPOOL_FOV    = -0.12f;   /* the view draws in a little as the drive fills */
static const float JUMP_FOV     = 0.35f;    /* and kicks out wider again in the tunnel */
static const float FOV_RATE     = 3.0f;     /* the view's ease, a share a second */
static const float SPOOL_TIME   = 1.6f;
static const float TRAVEL_TIME  = 2.6f;
static const float ARRIVE_TIME  = 0.9f;
static const Uint32 JUMP_CELLS  = 100003u;   /* rows of the field a jump goes past: a new stretch of markers */
static const float CELL         = 26.0f;    /* the markers' grid: one cell, maybe one marker */
enum { WRAP_CELLS = 1024, REACH_CELLS = 46, SIDE_CELLS = 4 };
static const float MARKER_SIZE  = 1.6f;     /* half a marker's arm */
static const float MARKER_SPREAD = 60.0f;   /* markers sit this high or low round the ship's height */
static const float CAM_UP       = 2.4f;     /* the camera above the ship */
static const float CAM_BACK     = 13.0f;    /* and behind it */
static const float CAM_PITCH    = 0.06f;    /* looking a little down */
static const float CAM_ROLL_SHARE = 0.4f;   /* the camera banks this share of the ship's bank */
static const float NEAR         = 0.5f;
static const float STAR_DISTANCE = 4000.0f;
static const float DUST_BOX     = 14.0f;
static const float DUST_STREAK  = 0.05f;
static const Uint32 TUNNEL_SEED = 0x5EEDu;
static const float LINE_WIDTH   = 2.0f;
static const float HUD_Y        = 950.0f;
static const float HUD_SIZE     = 24.0f;

enum { PHASE_CRUISE, PHASE_SPOOL, PHASE_TRAVEL, PHASE_ARRIVE };

/* Colours: art direction, so they stay in code. */
static const Color SHIP_COLOR   = { 0.4f, 1.0f, 0.9f, 1.0f };
static const Color ENGINE_COLOR = { 1.0f, 0.55f, 0.2f, 0.9f };
static const Color MARKERS[]    = { { 1.0f, 0.3f, 0.85f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, { 0.45f, 1.0f, 0.45f, 1.0f } };
enum { MARKER_COLORS = sizeof MARKERS / sizeof MARKERS[0] };
static const Color FLASH_COLOR  = { 0.6f, 0.8f, 1.0f, 1.0f };
static const Color HUD          = { 0.55f, 0.7f, 0.85f, 1.0f };
static const Color HUD_BRIGHT   = { 0.6f, 1.0f, 1.0f, 1.0f };

/* The ship: a dart of eight lines, in metres round its middle (x east, y up, z its nose). */
static const Vec3 SHIP_POINTS[5] = { { 0, 0, 3.0f }, { -2.2f, 0, -1.5f }, { 2.2f, 0, -1.5f }, { 0, 0.8f, -1.5f }, { 0, -0.3f, -1.5f } };
static const int SHIP_LINES[8][2] = { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 3 }, { 2, 3 }, { 1, 4 }, { 2, 4 }, { 3, 4 } };

void lab_speedfx_start(LabSpeedfx *s, Uint64 seed)
{
    s->cell0 = (Uint32)(seed % 4096u);   /* each seed starts in its own stretch of the field */
    s->speed = MIN_SPEED;
    speedfx3_fov_place(&s->fov, speedfx3_fov(BASE_FOV, s->speed, TOP_SPEED, EXTRA_FOV));
}

/* The throttle, the speed and the slide: the controls' part of a tick. */
static void fly(LabSpeedfx *s, const LabTick *t)
{
    const Input *in = t->in;
    const bool steering = s->phase == PHASE_CRUISE || s->phase == PHASE_ARRIVE;
    if (steering) s->throttle = clampf(s->throttle - in->move_y * THROTTLE_RATE * t->dt, 0.0f, 1.0f);   /* W: move_y -1 */
    const float want = MIN_SPEED + (TOP_SPEED - MIN_SPEED) * s->throttle;
    s->speed += (want - s->speed) * (1.0f - SDL_expf(-SPEED_RATE * t->dt));
    const float push = steering ? in->move_x : 0.0f;
    s->slide += (push * SLIDE_SPEED - s->slide) * (1.0f - SDL_expf(-SLIDE_RATE * t->dt));
    s->x = clampf(s->x + s->slide * t->dt, -SLIDE_LIMIT, SLIDE_LIMIT);
    s->bank = s->slide * BANK_PER_SLIDE;
    if (s->phase != PHASE_TRAVEL) s->z += s->speed * t->dt;   /* in the tunnel the field is left behind */
    const float wrap = (float)WRAP_CELLS * CELL;
    if (s->z >= wrap) {   /* both z and last tick's move together, so the frame's blend never jumps */
        s->z -= wrap;
        s->prev_z -= wrap;
        s->cell0 += (Uint32)WRAP_CELLS;
    }
}

/* The jump's phases, and the view each wants. */
static float jump(LabSpeedfx *s, const LabTick *t)
{
    s->phase_time += t->dt;
    s->flash = SDL_max(0.0f, s->flash - t->dt / ARRIVE_TIME);
    if (s->phase == PHASE_CRUISE && input_pressed(t->in, ACTION_FIRE)) {
        s->phase = PHASE_SPOOL;
        s->phase_time = 0.0f;
        lab_emit(t, EVT_LAB_PING, s->jumps, (float)GAME_WIDTH * 0.5f);
    } else if (s->phase == PHASE_SPOOL && s->phase_time >= SPOOL_TIME) {
        s->phase = PHASE_TRAVEL;
        s->phase_time = 0.0f;
    } else if (s->phase == PHASE_TRAVEL && s->phase_time >= TRAVEL_TIME) {
        s->phase = PHASE_ARRIVE;
        s->phase_time = 0.0f;
        s->cell0 += JUMP_CELLS;           /* somewhere else in the field */
        s->z = s->prev_z = 0.0f;          /* no blend from where it was */
        s->speed = TOP_SPEED;             /* dropping out fast, the throttle closed: it slows down */
        s->throttle = 0.0f;
        s->flash = 1.0f;
        s->jumps++;
        lab_emit(t, EVT_LAB_BOOM, s->jumps, (float)GAME_WIDTH * 0.5f);
    } else if (s->phase == PHASE_ARRIVE && s->phase_time >= ARRIVE_TIME) {
        s->phase = PHASE_CRUISE;
        s->phase_time = 0.0f;
    }
    const float fov = speedfx3_fov(BASE_FOV, s->speed, TOP_SPEED, EXTRA_FOV);
    if (s->phase == PHASE_SPOOL) return fov + SPOOL_FOV * smoothstepf(clampf(s->phase_time / SPOOL_TIME, 0.0f, 1.0f));
    if (s->phase == PHASE_TRAVEL) return BASE_FOV + EXTRA_FOV + JUMP_FOV * speedfx3_jump_fade(s->phase_time / TRAVEL_TIME);
    return fov;
}

void lab_speedfx_update(LabSpeedfx *s, const LabTick *t)
{
    s->prev_z = s->z;
    s->prev_x = s->x;
    s->prev_bank = s->bank;
    fly(s, t);
    const float want = jump(s, t);
    speedfx3_fov_follow(&s->fov, want, FOV_RATE, t->dt);
}

/* ---- drawing ---- */

/* One marker for each cell that holds one (about half): a jack of three
 * crossed lines, fading with distance. 'row' is the cell's row counted from
 * cell0 (the field's own frame), 'col' its column east. */
static void draw_marker(Renderer *r, const View3R *v, const LabSpeedfx *s, Sint32 row, Sint32 col, float strength)
{
    const Uint32 id = hash_mix_u32((s->cell0 + (Uint32)row) * 0x9E3779B1u ^ (Uint32)col * 0x85EBCA77u);
    if (hash_01(id, 0) > 0.5f) return;
    const Vec3 at = vec3(((float)col + hash_01(id, 1)) * CELL, (hash_01(id, 2) - 0.5f) * MARKER_SPREAD,
                         ((float)row + hash_01(id, 3)) * CELL);
    const float far = (float)REACH_CELLS * CELL;
    const float k = strength * clampf(1.0f - (at.z - v->base.eye.z) / far, 0.0f, 1.0f);
    if (k <= 0.0f) return;
    const Color c = color_scale(MARKERS[id % MARKER_COLORS], k * 1.3f);
    const float m = MARKER_SIZE;
    view3r_line(r, v, vec3_add(at, vec3(-m, 0, 0)), vec3_add(at, vec3(m, 0, 0)), LINE_WIDTH, c);
    view3r_line(r, v, vec3_add(at, vec3(0, -m, 0)), vec3_add(at, vec3(0, m, 0)), LINE_WIDTH, c);
    view3r_line(r, v, vec3_add(at, vec3(0, 0, -m)), vec3_add(at, vec3(0, 0, m)), LINE_WIDTH, c);
}

static void draw_markers(Renderer *r, const View3R *v, const LabSpeedfx *s, float strength)
{
    if (strength <= 0.0f) return;
    const Sint32 row0 = (Sint32)SDL_floorf(v->base.eye.z / CELL) - 1;
    const Sint32 col0 = (Sint32)SDL_floorf(v->base.eye.x / CELL);
    /* Far rows first, so near markers are drawn over far ones. */
    for (Sint32 row = row0 + REACH_CELLS; row >= row0; row--) {
        for (Sint32 col = col0 - SIDE_CELLS; col <= col0 + SIDE_CELLS; col++) draw_marker(r, v, s, row, col, strength);
    }
}

/* The ship: its dart turned by its bank, and an engine glow as bright as the throttle. */
static void draw_ship(Renderer *r, const View3R *v, Vec3 at, float bank, float throttle, float strength)
{
    const float cb = SDL_cosf(bank), sb = SDL_sinf(bank);
    Vec3 p[5];
    for (int i = 0; i < 5; i++) {   /* turned about the nose's axis: right wing down for a positive bank */
        const Vec3 q = SHIP_POINTS[i];
        p[i] = vec3_add(at, vec3(q.x * cb + q.y * sb, q.y * cb - q.x * sb, q.z));
    }
    for (int i = 0; i < 8; i++) view3r_line(r, v, p[SHIP_LINES[i][0]], p[SHIP_LINES[i][1]], LINE_WIDTH, color_scale(SHIP_COLOR, strength));
    Vec2 tail;
    if (view3r_project(v, vec3_add(at, vec3(0.0f, 0.1f, -1.7f)), &tail, NULL)) {
        const float k = strength * (0.3f + 0.7f * throttle);
        renderer_glow(r, tail, 18.0f + 30.0f * throttle, (Color){ ENGINE_COLOR.r * k, ENGINE_COLOR.g * k, ENGINE_COLOR.b * k, ENGINE_COLOR.a * k });
    }
}

/* The numbers along the bottom, and what the controls do. */
static void draw_hud(const LabSpeedfx *s, Renderer *r, float fov)
{
    static const char *const PHASES[] = { "CRUISING", "SPOOLING", "IN THE TUNNEL", "ARRIVED" };
    char text[96];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "SPEED %d M/S   VIEW %d DEG   %s   JUMPS %d", (int)SDL_lroundf(s->speed),
             (int)SDL_lroundf(fov * 180.0f / SDL_PI_F), PHASES[s->phase], s->jumps);
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, HUD_Y), HUD_SIZE, FONT_ALIGN_CENTER, HUD_BRIGHT);
    font_draw_text(r, "W/S: THROTTLE   A/D: SLIDE   FIRE: JUMP", vec2((float)GAME_WIDTH * 0.5f, HUD_Y + 44.0f), HUD_SIZE * 0.8f,
                   FONT_ALIGN_CENTER, HUD);
}

void lab_speedfx_draw(const LabSpeedfx *s, Renderer *r, float alpha, float time)
{
    const float z = lerpf(s->prev_z, s->z, alpha);
    const float x = lerpf(s->prev_x, s->x, alpha);
    const float bank = lerpf(s->prev_bank, s->bank, alpha);
    const float fov = speedfx3_fov_at(&s->fov, alpha);
    const Vec3 ship = vec3(x, 0.0f, z);
    const Basis3 basis = basis3_from_yaw_pitch_roll(0.0f, CAM_PITCH, bank * CAM_ROLL_SHARE);
    View3R v;
    view3r_init(&v, vec3(x, CAM_UP, z - CAM_BACK), &basis, fov, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
                vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), NEAR);

    /* How much of the world shows: all of it, except in the tunnel. */
    const float p = s->phase == PHASE_TRAVEL ? clampf((s->phase_time + alpha * GAME_TICK_DT) / TRAVEL_TIME, 0.0f, 1.0f) : -1.0f;
    const float world = p >= 0.0f ? 1.0f - speedfx3_jump_fade(p) : 1.0f;

    const Sky3Stars stars = sky3_stars_default(STAR_DISTANCE);
    sky3_draw_stars(r, &v, &stars, world, time);
    draw_markers(r, &v, s, world);
    Sky3Dust dust = sky3_dust_default(DUST_BOX, DUST_STREAK);
    dust.bright *= world;
    if (s->phase != PHASE_TRAVEL) sky3_draw_dust(r, &v, &dust, vec3(s->slide, 0.0f, s->speed));
    draw_ship(r, &v, ship, bank, s->throttle, 1.0f);

    const SpeedFx3Tunnel look = speedfx3_tunnel_default(TUNNEL_SEED);
    if (s->phase == PHASE_SPOOL) speedfx3_draw_spool(r, &v, &look, clampf(s->phase_time / SPOOL_TIME, 0.0f, 1.0f), time);
    if (p >= 0.0f) speedfx3_draw_jump(r, &v, &look, p, time);
    if (s->flash > 0.0f) {
        const float k = s->flash * s->flash;
        renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), (float)GAME_WIDTH, (float)GAME_HEIGHT,
                      (Color){ FLASH_COLOR.r * k, FLASH_COLOR.g * k, FLASH_COLOR.b * k, 0.7f * k });
    }
    draw_hud(s, r, fov);
}

void lab_speedfx_bot(const LabSpeedfx *s, Input *in, Uint64 tick)
{
    const Uint64 t = tick % 900u;
    in->axis[AXIS_MOVE_Y] = t < 200u ? -1.0f : (t >= 580u && t < 760u ? 1.0f : 0.0f);   /* W, then later S */
    in->axis[AXIS_MOVE_X] = (t >= 120u && t < 200u) ? 0.8f : ((t >= 780u && t < 860u) ? -0.8f : 0.0f);
    in->down[ACTION_FIRE] = s->phase == PHASE_CRUISE && t >= 250u && t < 254u;   /* a jump once the speed is up */
}
