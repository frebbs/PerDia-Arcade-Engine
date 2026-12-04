/* =============================================================================
 * game/lab_fog2d.c: the FOG 2D lab (see lab_fog2d.h)
 *
 * The rules (start / update) move the player, the camera and the circling
 * lamp, and draw each light's flicker from the tick's generator, so a replay
 * from the same seed flickers the same. The drawing gathers the lights at
 * this frame's in-between place, then draws in the order render/fog2d.h
 * gives: the room, the darkness, the shapes dimmed by the light where they
 * stand, the lights themselves; the help line after camera_end, on the
 * screen.
 * ============================================================================= */

#include "game/lab_fog2d.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "render/font.h"
#include "render/fog2d.h"
#include "render/neon.h"

/* The lab's numbers: world units, seconds and radians. */
static const float ROOM_W        = 3200.0f;  /* the room, from (0, 0) */
static const float ROOM_H        = 1900.0f;
static const float GRID          = 100.0f;   /* the floor's grid lines */
static const float WALK_SPEED    = 520.0f;   /* the player, units a second at a full push */
static const float FOLLOW_RATE   = 6.0f;     /* the camera's follow (render/camera.h) */
static const float ZOOM_OUT      = 0.55f;    /* the camera's zoom after ALT */
static const float ZOOM_RATE     = 1.5f;     /* zoom change a second */
static const float SIGHT_START   = 460.0f;   /* the lantern's sight radius */
static const float SIGHT_MIN     = 160.0f;
static const float SIGHT_MAX     = 1200.0f;
static const float SIGHT_STEP    = 40.0f;    /* a wheel notch */
static const float SIGHT_RATE    = 500.0f;   /* units a second with the arrows held */
static const float LANTERN_CLEAR = 0.3f;     /* the lantern's clear radius, a share of its sight */
static const float LAMP_CLEAR    = 70.0f;    /* the lamps' clear and sight radii */
static const float LAMP_SIGHT    = 380.0f;
static const float ORBIT_RATE    = 0.35f;    /* the moving lamp, radians a second */
static const float ORBIT_RADIUS  = 560.0f;
static const float FLICKER_LOW   = 0.55f;    /* a flickering light's strength, between this and 1 */
static const float FLICKER_EASE  = 0.35f;    /* the share of the way to a new strength it goes each tick */
static const float FLOOR_LIGHT   = 0.04f;    /* what is seen where no light reaches */
static const float FOG_CELL      = 48.0f;    /* the darkness's grid */
static const float LINE_WIDTH    = 3.0f;
static const float HELP_Y        = 1040.0f;  /* the help line, screen units */
static const float HELP_SIZE     = 22.0f;

/* The two lamps that stand still. */
static const Vec2 FIXED_LAMPS[2] = { { 700.0f, 520.0f }, { 2500.0f, 1350.0f } };

/* Colours: art direction, so they stay in code. */
static const Color FLOOR      = { 0.025f, 0.035f, 0.07f, 1.0f };
static const Color FLOOR_LINE = { 0.10f, 0.16f, 0.30f, 1.0f };
static const Color WALL       = { 0.30f, 0.55f, 1.0f, 1.0f };
static const Color LANTERN    = { 1.0f, 0.85f, 0.45f, 1.0f };
static const Color LAMP       = { 0.5f, 1.0f, 0.85f, 1.0f };
static const Color PLAYER     = { 1.0f, 0.95f, 0.8f, 1.0f };
static const Color HELP       = { 0.55f, 0.7f, 0.85f, 1.0f };
static const Color SHAPES[]   = {
    { 0.3f, 0.9f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.85f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, { 0.45f, 1.0f, 0.45f, 1.0f }, { 1.0f, 0.45f, 0.3f, 1.0f },
};
enum { SHAPE_COLORS = sizeof SHAPES / sizeof SHAPES[0] };   /* bytes of the table / bytes of one colour */
enum { SHAPE_COLS = 11, SHAPE_ROWS = 6 };                     /* the shapes stand on a loose grid */

/* The bot's loop: four corners of the room, a few seconds each. */
static const Vec2 BOT_CORNERS[4] = { { 600.0f, 450.0f }, { 2600.0f, 500.0f }, { 2700.0f, 1450.0f }, { 500.0f, 1400.0f } };

/* Where the circling lamp is at angle 'a'. */
static Vec2 orbit_lamp(float a)
{
    return vec2(ROOM_W * 0.5f + SDL_cosf(a) * ORBIT_RADIUS * 1.6f, ROOM_H * 0.5f + SDL_sinf(a) * ORBIT_RADIUS);
}

void lab_fog2d_start(LabFog2d *s, Uint64 seed)
{
    (void)seed;   /* the flicker is drawn from the tick's generator, already seeded */
    s->pos = s->prev_pos = vec2(ROOM_W * 0.5f, ROOM_H * 0.5f);
    camera_init(&s->camera, s->pos);
    s->zoom_target = 1.0f;
    s->sight = SIGHT_START;
    for (int i = 0; i <= LAB_FOG2D_LAMPS; i++) s->strength[i] = s->prev_strength[i] = 1.0f;
}

void lab_fog2d_update(LabFog2d *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_pos = s->pos;
    s->prev_orbit = s->orbit;
    for (int i = 0; i <= LAB_FOG2D_LAMPS; i++) s->prev_strength[i] = s->strength[i];

    s->pos.x = clampf(s->pos.x + in->move_x * WALK_SPEED * t->dt, 0.0f, ROOM_W);
    s->pos.y = clampf(s->pos.y + in->move_y * WALK_SPEED * t->dt, 0.0f, ROOM_H);
    s->orbit += ORBIT_RATE * t->dt;
    if (s->orbit > 2.0f * SDL_PI_F) { s->orbit -= 2.0f * SDL_PI_F; s->prev_orbit -= 2.0f * SDL_PI_F; }

    if (input_pressed(in, ACTION_FIRE)) {
        s->flicker = !s->flicker;
        s->toggles++;
        lab_emit(t, EVT_LAB_PING, s->flicker, (float)GAME_WIDTH * 0.5f);
    }
    if (input_pressed(in, ACTION_ALT)) {
        s->zoom_target = s->zoom_target < 1.0f ? 1.0f : ZOOM_OUT;
        lab_emit(t, EVT_LAB_PING, 2, (float)GAME_WIDTH * 0.5f);
    }
    /* The wheel up (or the up arrow) widens the lantern's sight. */
    s->sight += in->wheel * SIGHT_STEP - in->axis[AXIS_LOOK_Y] * SIGHT_RATE * t->dt;
    s->sight = clampf(s->sight, SIGHT_MIN, SIGHT_MAX);

    /* Each light eases towards a new strength every tick while flickering,
     * back to steady when not. The generator is used every tick either way,
     * so turning the flicker on or off does not change what comes after. */
    for (int i = 0; i <= LAB_FOG2D_LAMPS; i++) {
        const float wobble = rng_float_range(t->rng, FLICKER_LOW, 1.0f);
        const float target = s->flicker ? wobble : 1.0f;
        s->strength[i] += (target - s->strength[i]) * FLICKER_EASE;
    }

    s->camera.zoom = approachf(s->camera.zoom, s->zoom_target, ZOOM_RATE * t->dt);
    camera_follow(&s->camera, s->pos, FOLLOW_RATE, t->dt);
}

/* The lights at this frame's in-between place: the lantern first, then the
 * lamps. Writes into 'out' (room for LAB_FOG2D_LAMPS + 1) and returns how many. */
static int gather_lights(const LabFog2d *s, float alpha, Fog2dLight *out)
{
    const Vec2 places[LAB_FOG2D_LAMPS + 1] = {
        vec2_lerp(s->prev_pos, s->pos, alpha), FIXED_LAMPS[0], FIXED_LAMPS[1], orbit_lamp(s->prev_orbit + (s->orbit - s->prev_orbit) * alpha),
    };
    for (int i = 0; i <= LAB_FOG2D_LAMPS; i++) {
        SDL_zero(out[i]);
        out[i].pos = places[i];
        out[i].clear = i == 0 ? s->sight * LANTERN_CLEAR : LAMP_CLEAR;
        out[i].sight = i == 0 ? s->sight : LAMP_SIGHT;
        out[i].strength = s->prev_strength[i] + (s->strength[i] - s->prev_strength[i]) * alpha;
    }
    return LAB_FOG2D_LAMPS + 1;
}

/* The floor, its grid and the walls: lit only by the lights, so drawn first,
 * under the darkness. Only the lines in view are drawn. */
static void draw_room(Renderer *r, Vec2 lo, Vec2 hi)
{
    renderer_rect(r, vec2(ROOM_W * 0.5f, ROOM_H * 0.5f), ROOM_W, ROOM_H, FLOOR);
    const int c0 = SDL_max(0, (int)(lo.x / GRID)), c1 = SDL_min((int)(ROOM_W / GRID), (int)(hi.x / GRID) + 1);
    const int r0 = SDL_max(0, (int)(lo.y / GRID)), r1 = SDL_min((int)(ROOM_H / GRID), (int)(hi.y / GRID) + 1);
    for (int c = c0; c <= c1; c++) renderer_line(r, vec2((float)c * GRID, 0.0f), vec2((float)c * GRID, ROOM_H), 1.5f, FLOOR_LINE);
    for (int row = r0; row <= r1; row++) renderer_line(r, vec2(0.0f, (float)row * GRID), vec2(ROOM_W, (float)row * GRID), 1.5f, FLOOR_LINE);
    const Vec2 corners[4] = { { 0.0f, 0.0f }, { ROOM_W, 0.0f }, { ROOM_W, ROOM_H }, { 0.0f, ROOM_H } };
    neon_poly(r, corners, 4, vec2(0.0f, 0.0f), LINE_WIDTH * 2.0f, WALL);
}

/* The shapes: a loose grid of turning polygons, each dimmed by the light
 * where it stands (gone where no light reaches past the floor). */
static void draw_shapes(Renderer *r, const Fog2d *fog, const Fog2dLight *lights, int count, float time)
{
    const float dx = ROOM_W / (float)SHAPE_COLS, dy = ROOM_H / (float)SHAPE_ROWS;
    for (int row = 0; row < SHAPE_ROWS; row++) {
        for (int col = 0; col < SHAPE_COLS; col++) {
            const int i = row * SHAPE_COLS + col;
            /* A fixed jitter from the index, so the grid does not look like one. */
            const float jx = (float)((i * 37) % 11 - 5) * 0.06f, jy = (float)((i * 53) % 9 - 4) * 0.07f;
            const Vec2 at = vec2(((float)col + 0.5f + jx) * dx, ((float)row + 0.5f + jy) * dy);
            const float k = fog2d_light(fog, lights, count, at);
            if (k <= 0.01f) continue;   /* lost in the dark: nothing to draw */
            const int sides = 3 + i % 4;
            const float size = 36.0f + (float)(i % 5) * 9.0f;
            const float turn = time * (0.3f + (float)(i % 3) * 0.2f) * ((i % 2) ? 1.0f : -1.0f);
            neon_ngon(r, at, size, sides, turn, LINE_WIDTH, fog2d_fade(SHAPES[i % SHAPE_COLORS], k));
        }
    }
}

/* The lights themselves: a glow and a ring, never dimmed. */
static void draw_lights(Renderer *r, const Fog2dLight *lights, int count)
{
    for (int i = 0; i < count; i++) {
        const Color c = i == 0 ? LANTERN : LAMP;
        renderer_glow(r, lights[i].pos, 70.0f, color_with_alpha(c, 0.45f * lights[i].strength));
        neon_ring(r, lights[i].pos, i == 0 ? 14.0f : 18.0f, 16, LINE_WIDTH, color_scale(c, lights[i].strength));
    }
}

void lab_fog2d_draw(const LabFog2d *s, Renderer *r, float alpha, float time)
{
    Fog2d fog = fog2d_default();
    fog.floor = FLOOR_LIGHT;
    fog.cell = FOG_CELL;
    Fog2dLight lights[LAB_FOG2D_LAMPS + 1];
    const int count = gather_lights(s, alpha, lights);

    camera_begin(&s->camera, r, alpha, vec2(0.0f, 0.0f));
    Vec2 view_min, view_max;
    camera_view(&s->camera, &view_min, &view_max);
    draw_room(r, view_min, view_max);
    fog2d_draw_darkness(r, &fog, lights, count, view_min, view_max);
    draw_shapes(r, &fog, lights, count, time);
    draw_lights(r, lights, count);
    neon_ngon(r, lights[0].pos, 26.0f, 4, SDL_PI_F * 0.25f, LINE_WIDTH, PLAYER);   /* the player under the lantern */
    camera_end(r);

    char text[128];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "WASD: WALK   FIRE: FLICKER %s   WHEEL OR UP/DOWN: SIGHT %d   ALT: ZOOM",
             s->flicker ? "ON" : "OFF", (int)s->sight);
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
}

void lab_fog2d_bot(const LabFog2d *s, Input *in, Uint64 tick)
{
    /* Walk towards the corner of this stretch of the loop, slowing near it. */
    const Vec2 goal = BOT_CORNERS[(tick / 240) % 4];
    const Vec2 to = vec2_sub(goal, s->pos);
    const float len = vec2_length(to);
    const float push = len > 1.0f ? SDL_min(1.0f, len / 200.0f) / len : 0.0f;
    in->axis[AXIS_MOVE_X] = to.x * push;
    in->axis[AXIS_MOVE_Y] = to.y * push;
    in->down[ACTION_FIRE] = (tick % 300) >= 100 && (tick % 300) < 103;   /* flicker on, then off at the next */
    in->down[ACTION_ALT] = (tick % 420) >= 200 && (tick % 420) < 203;   /* zoom out, then back */
    in->wheel = (tick % 30) != 0 ? 0.0f : (((tick / 480) % 2 == 0) ? 1.0f : -1.0f);   /* a notch every half second */
}
