/* =============================================================================
 * game/lab_cockpit.c: the COCKPIT lab (see lab_cockpit.h)
 *
 * The rules (start, update) fly one craft: the arrows ease a roll rate and
 * a pitch rate (left alone, the craft levels itself), a bank turns it, the
 * throttle sets the speed it eases to. The cockpit eye is a rigid Chase3
 * on the craft. The frame's sway is part of the state too: its lean eases
 * after the roll's rate and its dip after the pitch's, so the drawing only
 * blends two ticks' values.
 *
 * The drawing builds the rolling camera from the eye, draws the world
 * (stars, a floor grid, the hashed markers), then the cockpit over it:
 * cockpit_draw_frame and cockpit_draw_gauges with this frame's pose (the
 * sway, the dip and a small rumble) and readings.
 * ============================================================================= */

#include "game/lab_cockpit.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/hash.h"
#include "core/math.h"
#include "render/font.h"
#include "render3d/clip3d.h"
#include "render3d/orient3d.h"
#include "render3d/sky3d.h"
#include "ui/cockpit.h"

/* The lab's numbers: metres, seconds and radians. */
static const float MIN_SPEED     = 20.0f;    /* the speed at a closed throttle */
static const float TOP_SPEED     = 240.0f;   /* at a full one */
static const float THROTTLE_RATE = 0.5f;     /* throttle a second while W or S is held */
static const float SPEED_RATE    = 1.0f;     /* how fast the speed eases to the throttle's (a share a second) */
static const float ROLL_RATE     = 1.8f;     /* the roll's rate at a full push */
static const float PITCH_RATE    = 0.7f;     /* the pitch's */
static const float RATE_EASE     = 5.0f;     /* how fast the rates follow the arrows */
static const float LEVEL_RATE    = 1.2f;     /* left alone, the roll and the pitch ease back to level, a share a second */
static const float ROLL_LIMIT    = 1.2f;
static const float PITCH_LIMIT   = 0.5f;
static const float TURN_PER_BANK = 0.9f;     /* radians a second of turn at a 90 degree bank */
static const float CLIMB_LIMIT   = 30.0f;    /* the craft stays within this of the markers' middle height */
static const float SWAY_PER_RATE = 0.06f;    /* the frame's lean for each radian a second of roll */
static const float SWAY_LIMIT    = 0.09f;
static const float DIP_PER_RATE  = 60.0f;    /* its drop, screen units for each radian a second of pitch */
static const float SWAY_EASE     = 4.0f;
static const float RUMBLE        = 2.5f;     /* the rumble's size at a full throttle, screen units */
static const float CELL          = 40.0f;    /* the markers' grid: one cell, maybe one marker */
enum { WRAP_CELLS = 1024, REACH_CELLS = 12, FLOOR_LINES = 12 };
static const float MARKER_SIZE   = 1.8f;     /* half a marker's arm */
static const float MARKER_SPREAD = 70.0f;    /* the markers' heights span this round 0 */
static const float FLOOR_Y       = -60.0f;
static const float FLOOR_STEP    = 80.0f;    /* the floor grid's spacing */
static const float EYE_UP        = 0.6f;     /* the cockpit eye above the craft's middle */
static const float EYE_FORWARD   = 1.5f;     /* and ahead of it */
static const float VIEW_FOV      = 1.35f;
static const float NEAR          = 0.3f;
static const float STAR_DISTANCE = 3000.0f;
static const float LINE_WIDTH    = 2.0f;
static const float HELP_GAP      = 70.0f;    /* the help line sits this far above the dash's hump */
static const float HELP_SIZE     = 20.0f;

/* Colours: art direction, so they stay in code. */
static const Color MARKERS[] = { { 1.0f, 0.3f, 0.85f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, { 0.45f, 1.0f, 0.45f, 1.0f } };
enum { MARKER_COLORS = sizeof MARKERS / sizeof MARKERS[0] };
static const Color FLOOR_COLOR = { 0.15f, 0.35f, 0.6f, 0.6f };
static const Color HELP        = { 0.55f, 0.7f, 0.85f, 1.0f };

enum { STYLE_COUNT = 3 };
static const char *const STYLE_NAMES[STYLE_COUNT] = { "FIGHTER", "SHUTTLE", "RACER" };

/* The three looks: the engine's default, and two changed from it. */
static CockpitStyle look(int which)
{
    CockpitStyle st = cockpit_style_default();
    st.tape_step = 20.0f;
    if (which == 1) {   /* a shuttle: a heavy frame of thick posts, a flat bow, amber */
        const Color amber = { 1.0f, 0.65f, 0.25f, 1.0f };
        st.strut_foot = 520.0f;
        st.strut_head = 150.0f;
        st.strut_curve = 12.0f;
        st.strut_width = 90.0f;
        st.bow_y = 160.0f;
        st.bow_curve = 15.0f;
        st.bow_width = 70.0f;
        st.dash_y = 810.0f;
        st.dash_rise = 15.0f;
        st.line = amber;
        st.gauge = amber;
        st.gauge_hot = (Color){ 0.5f, 1.0f, 0.6f, 1.0f };
        st.glass = (Color){ 0.5f, 0.4f, 0.2f, 0.08f };
    } else if (which == 2) {   /* a racer: thin swept posts, no bow, a tall hump, magenta */
        const Color magenta = { 1.0f, 0.3f, 0.85f, 1.0f };
        st.strut_foot = 160.0f;
        st.strut_curve = 80.0f;
        st.strut_width = 18.0f;
        st.bow_width = 0.0f;
        st.dash_y = 900.0f;
        st.dash_rise = 100.0f;
        st.line = magenta;
        st.gauge = magenta;
        st.glass.a = 0.0f;
    }
    return st;
}

static Quat craft_turn(const LabCockpit *s)
{
    return quat_from_yaw_pitch_roll(s->yaw, s->pitch, s->roll);
}

static Chase3Offset eye_offset(void)
{
    return (Chase3Offset){ .right = 0.0f, .up = EYE_UP, .forward = EYE_FORWARD };
}

void lab_cockpit_start(LabCockpit *s, Uint64 seed)
{
    const float period = (float)WRAP_CELLS * CELL;
    s->pos = s->prev_pos = vec3((float)(seed % 997u) / 997.0f * period, 0.0f, 0.0f);   /* each seed starts in its own spot */
    s->speed = MIN_SPEED;
    s->throttle = 0.1f;
    chase3_place(&s->eye, craft_turn(s), s->pos, eye_offset());
}

/* Moves 'v' by whole periods of the field so it stays within one: the field repeats, so nothing shows. */
static float wrap_shift(float v)
{
    const float period = (float)WRAP_CELLS * CELL;
    if (v >= period) return -period;
    if (v < 0.0f) return period;
    return 0.0f;
}

/* Eases '*now' towards 'want', a share 1 - e^(-rate dt) of the way. */
static void ease(float *now, float want, float rate, float dt)
{
    *now += (want - *now) * (1.0f - SDL_expf(-rate * dt));
}

/* The throttle, the rates, the turn and the move: the controls' part of a tick. */
static void fly(LabCockpit *s, const LabTick *t)
{
    const Input *in = t->in;
    const float dt = t->dt;
    s->throttle = clampf(s->throttle - in->move_y * THROTTLE_RATE * dt, 0.0f, 1.0f);   /* W: move_y -1 */
    ease(&s->speed, MIN_SPEED + (TOP_SPEED - MIN_SPEED) * s->throttle, SPEED_RATE, dt);
    const float push_roll = in->axis[AXIS_LOOK_X], push_pitch = in->axis[AXIS_LOOK_Y];   /* up arrow: -1, nose up */
    /* Held: the rate the arrow asks; let go: a rate that brings the craft back to level. */
    ease(&s->roll_rate, push_roll != 0.0f ? push_roll * ROLL_RATE : -s->roll * LEVEL_RATE, RATE_EASE, dt);
    ease(&s->pitch_rate, push_pitch != 0.0f ? push_pitch * PITCH_RATE : -s->pitch * LEVEL_RATE, RATE_EASE, dt);
    s->roll = clampf(s->roll + s->roll_rate * dt, -ROLL_LIMIT, ROLL_LIMIT);
    s->pitch = clampf(s->pitch + s->pitch_rate * dt, -PITCH_LIMIT, PITCH_LIMIT);
    s->yaw += TURN_PER_BANK * SDL_sinf(s->roll) * dt;   /* banked right, it turns right */
    if (s->yaw > SDL_PI_F) s->yaw -= 2.0f * SDL_PI_F;
    if (s->yaw < -SDL_PI_F) s->yaw += 2.0f * SDL_PI_F;
    const Basis3 b = quat_to_basis(craft_turn(s));
    s->pos = vec3_add(s->pos, vec3_scale(b.forward, s->speed * dt));
    s->pos.y = clampf(s->pos.y, -CLIMB_LIMIT, CLIMB_LIMIT);
}

void lab_cockpit_update(LabCockpit *s, const LabTick *t)
{
    s->prev_pos = s->pos;
    s->prev_sway = s->sway;
    s->prev_dip = s->dip;
    chase3_begin_tick(&s->eye);
    fly(s, t);
    /* The field repeats: past its edge, the craft, last tick's place and the eye all move back one period together. */
    const Vec3 shift = vec3(wrap_shift(s->pos.x), 0.0f, wrap_shift(s->pos.z));
    s->pos = vec3_add(s->pos, shift);
    s->prev_pos = vec3_add(s->prev_pos, shift);
    s->eye.pos = vec3_add(s->eye.pos, shift);
    s->eye.prev_pos = vec3_add(s->eye.prev_pos, shift);
    chase3_follow(&s->eye, craft_turn(s), s->pos, eye_offset(), 0.0f, true, t->dt);   /* rigid: the cockpit eye */
    /* The frame lags the craft: it leans with the roll's rate and drops with the pitch's (nose down: the dash drops). */
    ease(&s->sway, clampf(s->roll_rate * SWAY_PER_RATE, -SWAY_LIMIT, SWAY_LIMIT), SWAY_EASE, t->dt);
    ease(&s->dip, s->pitch_rate * DIP_PER_RATE, SWAY_EASE, t->dt);
    if (input_pressed(t->in, ACTION_FIRE)) {
        s->style = (s->style + 1) % STYLE_COUNT;
        s->presses++;
        lab_emit(t, EVT_LAB_PING, s->style, (float)GAME_WIDTH * 0.5f);
    }
}

/* ---- drawing ---- */

/* A marker for about half the cells: a jack of three crossed lines, fading with distance. */
static void draw_marker(Renderer *r, const View3R *v, Sint32 row, Sint32 col)
{
    const Uint32 wr = (Uint32)(((row % WRAP_CELLS) + WRAP_CELLS) % WRAP_CELLS), wc = (Uint32)(((col % WRAP_CELLS) + WRAP_CELLS) % WRAP_CELLS);
    const Uint32 id = hash_mix_u32(wr * 0x9E3779B1u ^ wc * 0x85EBCA77u);
    if (hash_01(id, 0) > 0.5f) return;
    const Vec3 at = vec3(((float)col + hash_01(id, 1)) * CELL, (hash_01(id, 2) - 0.5f) * MARKER_SPREAD, ((float)row + hash_01(id, 3)) * CELL);
    const float far = (float)REACH_CELLS * CELL;
    const float k = clampf(1.0f - vec3_length(vec3_sub(at, v->base.eye)) / far, 0.0f, 1.0f);
    if (k <= 0.0f) return;
    const Color c = color_scale(MARKERS[id % MARKER_COLORS], k * 1.3f);
    const float m = MARKER_SIZE;
    view3r_line(r, v, vec3_add(at, vec3(-m, 0, 0)), vec3_add(at, vec3(m, 0, 0)), LINE_WIDTH, c);
    view3r_line(r, v, vec3_add(at, vec3(0, -m, 0)), vec3_add(at, vec3(0, m, 0)), LINE_WIDTH, c);
    view3r_line(r, v, vec3_add(at, vec3(0, 0, -m)), vec3_add(at, vec3(0, 0, m)), LINE_WIDTH, c);
}

/* The floor: a grid of lines under the markers, round the eye, to show the roll against. */
static void draw_floor(Renderer *r, const View3R *v)
{
    const Vec3 e = v->base.eye;
    const float x0 = SDL_floorf(e.x / FLOOR_STEP) * FLOOR_STEP, z0 = SDL_floorf(e.z / FLOOR_STEP) * FLOOR_STEP;
    const float reach = (float)FLOOR_LINES * FLOOR_STEP;
    for (int i = -FLOOR_LINES; i <= FLOOR_LINES; i++) {
        const float x = x0 + (float)i * FLOOR_STEP, z = z0 + (float)i * FLOOR_STEP;
        view3r_line(r, v, vec3(x, FLOOR_Y, z0 - reach), vec3(x, FLOOR_Y, z0 + reach), 1.5f, FLOOR_COLOR);
        view3r_line(r, v, vec3(x0 - reach, FLOOR_Y, z), vec3(x0 + reach, FLOOR_Y, z), 1.5f, FLOOR_COLOR);
    }
}

void lab_cockpit_draw(const LabCockpit *s, Renderer *r, float alpha, float time)
{
    const Basis3 basis = chase3_basis_at(&s->eye, alpha);
    View3R v;
    view3r_init(&v, chase3_eye_at(&s->eye, alpha), &basis, VIEW_FOV, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
                vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), NEAR);
    const Sky3Stars stars = sky3_stars_default(STAR_DISTANCE);
    sky3_draw_stars(r, &v, &stars, 1.0f, time);
    draw_floor(r, &v);
    const Sint32 row0 = (Sint32)SDL_floorf(v.base.eye.z / CELL), col0 = (Sint32)SDL_floorf(v.base.eye.x / CELL);
    for (Sint32 row = row0 - REACH_CELLS; row <= row0 + REACH_CELLS; row++) {
        for (Sint32 col = col0 - REACH_CELLS; col <= col0 + REACH_CELLS; col++) draw_marker(r, &v, row, col);
    }

    /* The cockpit over the world: the pose from the state's sway, plus a rumble that grows with the throttle. */
    const CockpitStyle style = look(s->style);
    const float rumble = RUMBLE * s->throttle * s->throttle;
    const CockpitPose pose = {
        .roll = lerpf(s->prev_sway, s->sway, alpha),
        .offset = vec2(rumble * SDL_sinf(time * 53.0f), lerpf(s->prev_dip, s->dip, alpha) + rumble * SDL_sinf(time * 71.0f + 1.0f)),
    };
    const CockpitReadings read = { .speed = s->speed, .throttle = s->throttle, .pitch = s->pitch, .roll = s->roll };
    cockpit_draw_frame(r, &style, &pose);
    cockpit_draw_gauges(r, &style, &pose, &read);

    char text[96];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "ARROWS: ROLL AND PITCH   W/S: THROTTLE   FIRE: LOOK %s", STYLE_NAMES[s->style]);
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, style.dash_y - style.dash_rise - HELP_GAP), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
}

void lab_cockpit_bot(const LabCockpit *s, Input *in, Uint64 tick)
{
    (void)s;   /* the craft levels itself, so a timed script is enough */
    const Uint64 t = tick % 480u;
    in->axis[AXIS_MOVE_Y] = tick < 150u ? -1.0f : ((t >= 400u && t < 430u) ? 1.0f : 0.0f);   /* W, then a little S now and then */
    in->axis[AXIS_LOOK_X] = t < 50u ? 1.0f : ((t >= 240u && t < 300u) ? -1.0f : 0.0f);         /* roll right, level, roll left */
    in->axis[AXIS_LOOK_Y] = (t >= 120u && t < 150u) ? -1.0f : ((t >= 330u && t < 350u) ? 1.0f : 0.0f);
    in->down[ACTION_FIRE] = (tick % 300u) >= 200u && (tick % 300u) < 203u;   /* a new look every five seconds */
}
