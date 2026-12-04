/* =============================================================================
 * game/lab_particles.c: the PARTICLES lab (see lab_particles.h)
 *
 * The order of drawing is the point of this lab. Between camera_begin and
 * camera_end, everything is in world units and the camera's zoom is the
 * renderer's scale. particles_draw draws each particle smaller round its
 * own place with renderer_push_scale, which multiplies into that zoom, and
 * renderer_pop_scale, which puts the zoom back. So what is drawn after the
 * particles (the grid, the cyan squares) lands exactly where what was
 * drawn before them (the magenta squares) did. ALT replaces the pop's
 * careful restore with a reset to 1, the way it used to be, to show what
 * goes wrong.
 *
 * start / update are pure (the particles' randomness comes from their own
 * generator, seeded from the lab's seed); draw only reads the state.
 * ============================================================================= */

#include "game/lab_particles.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: world units, seconds. */
static const float ZOOM_RATE    = 1.0f;     /* zoom change at a full push: x e (2.7) a second */
static const float WHEEL_STEP   = 1.15f;    /* the zoom's change for one wheel notch */
static const float ZOOM_MIN     = 0.4f;
static const float ZOOM_MAX     = 3.0f;
static const float PAN_SPEED    = 600.0f;   /* screen units a second at a full push (slower in world units zoomed in) */
static const float WORLD_HALF_W = 1200.0f;  /* the grid's extent round the world's middle */
static const float WORLD_HALF_H = 800.0f;
static const float GRID_STEP    = 100.0f;
static const float SQUARE_SIZE  = 70.0f;    /* a reference square, middle to corner */
static const float HEADER_Y     = 100.0f;   /* a pointer above this is on the header strip: burst mid-screen */
static const float HELP_Y       = 980.0f;
static const float HELP_SIZE    = 24.0f;

/* Where the reference squares are, world units. */
static const Vec2 SQUARES[] = {
    { 0.0f, 0.0f }, { -450.0f, -250.0f }, { 450.0f, -250.0f }, { -450.0f, 250.0f }, { 450.0f, 250.0f },
};
enum { SQUARE_COUNT = sizeof SQUARES / sizeof SQUARES[0] };

/* Colours: art direction, so they stay in code. FIRE steps through BURST. */
static const Color BURST[] = {
    { 1.0f, 0.55f, 0.2f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.85f, 1.0f }, { 0.5f, 1.0f, 0.4f, 1.0f },
};
enum { BURST_COUNT = sizeof BURST / sizeof BURST[0] };
static const Color GRID   = { 0.15f, 0.3f, 0.6f, 0.8f };
static const Color BEFORE = { 0.6f, 0.12f, 0.45f, 1.0f };   /* drawn before the particles */
static const Color AFTER  = { 0.3f, 1.0f, 1.0f, 1.0f };    /* drawn after them: on top of BEFORE when right */
static const Color HELP   = { 0.55f, 0.7f, 0.85f, 1.0f };
static const Color PANEL  = { 0.0f, 0.0f, 0.0f, 0.7f };
static const Color WARN   = { 1.0f, 0.45f, 0.3f, 1.0f };

void lab_particles_start(LabParticles *s, Uint64 seed)
{
    particles_init(&s->ps, seed);
    camera_init(&s->cam, vec2(0.0f, 0.0f));
}

/* Where FIRE bursts: the world point under the pointer, or the view's
 * middle when the pointer is up on the header strip. */
static Vec2 burst_at(const LabParticles *s, const Input *in)
{
    if (in->mouse_y < HEADER_Y) return s->cam.pos;
    return camera_to_world(&s->cam, vec2(in->mouse_x, in->mouse_y));
}

void lab_particles_update(LabParticles *s, const LabTick *t)
{
    const Input *in = t->in;
    Camera *c = &s->cam;
    c->prev_pos = c->pos;

    /* Zoom: W (move_y -1) zooms in, S out; the wheel steps (up = in). */
    c->zoom *= SDL_expf(-in->move_y * ZOOM_RATE * t->dt) * SDL_powf(WHEEL_STEP, in->wheel);
    c->zoom = clampf(c->zoom, ZOOM_MIN, ZOOM_MAX);
    /* Move: A / D and the arrows, at a steady speed on the screen. */
    const Vec2 push = vec2(in->move_x + in->axis[AXIS_LOOK_X], in->axis[AXIS_LOOK_Y]);
    c->pos = vec2_add(c->pos, vec2_scale(push, PAN_SPEED * t->dt / c->zoom));
    c->pos.x = clampf(c->pos.x, -WORLD_HALF_W, WORLD_HALF_W);
    c->pos.y = clampf(c->pos.y, -WORLD_HALF_H, WORLD_HALF_H);

    if (input_pressed(in, ACTION_FIRE)) {
        const Vec2 at = burst_at(s, in);
        particles_explosion(&s->ps, at, BURST[s->bursts % BURST_COUNT]);
        s->bursts++;
        lab_emit(t, EVT_LAB_BOOM, s->bursts, camera_to_screen(c, at).x);
    }
    if (input_pressed(in, ACTION_ALT)) {
        s->old_way = !s->old_way;
        lab_emit(t, EVT_LAB_PING, s->old_way ? 1 : 0, (float)GAME_WIDTH * 0.5f);
    }
    particles_update(&s->ps, t->dt);
}

/* The reference squares, axis-aligned ('turn' a quarter of a right angle
 * puts a 4-gon's corners on the diagonals). */
static void draw_squares(Renderer *r, float width, Color color)
{
    for (int i = 0; i < SQUARE_COUNT; i++) {
        neon_ngon(r, SQUARES[i], SQUARE_SIZE, 4, SDL_PI_F * 0.25f, width, color);
    }
}

/* The world's grid, in world units. */
static void draw_grid(Renderer *r)
{
    /* Int counters, so the lines do not drift with float sums. */
    const int columns = (int)SDL_floorf(2.0f * WORLD_HALF_W / GRID_STEP), rows = (int)SDL_floorf(2.0f * WORLD_HALF_H / GRID_STEP);
    for (int i = 0; i <= columns; i++) {
        const float x = -WORLD_HALF_W + (float)i * GRID_STEP;
        renderer_line(r, vec2(x, -WORLD_HALF_H), vec2(x, WORLD_HALF_H), 2.0f, GRID);
    }
    for (int i = 0; i <= rows; i++) {
        const float y = -WORLD_HALF_H + (float)i * GRID_STEP;
        renderer_line(r, vec2(-WORLD_HALF_W, y), vec2(WORLD_HALF_W, y), 2.0f, GRID);
    }
}

void lab_particles_draw(const LabParticles *s, Renderer *r, float alpha, float time)
{
    (void)time;
    camera_begin(&s->cam, r, alpha, vec2(0.0f, 0.0f));
    draw_squares(r, 10.0f, BEFORE);          /* BEFORE the particles: wide magenta */
    particles_draw(&s->ps, r, alpha, NULL);  /* each one pushes WORLD_SCALE and pops it */
    if (s->old_way) {
        renderer_reset_scale(r);             /* what particles_draw used to leave behind */
    }
    draw_grid(r);                            /* AFTER the particles: still zoomed? */
    draw_squares(r, 3.0f, AFTER);
    camera_end(r);

    /* A dark band behind the help, so the world does not muddle the words. */
    renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, HELP_Y - 30.0f), (float)GAME_WIDTH, 130.0f, PANEL);
    char text[96];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "ZOOM %.2f   BURSTS %d   PARTICLES %d", (double)s->cam.zoom, s->bursts,
             particles_alive(&s->ps));
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, HELP_Y - 40.0f), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
    font_draw_text(r, s->old_way ? "ALT: THE OLD WAY - THE ZOOM IS LOST AFTER THE PARTICLES"
                                 : "THE GRID AND CYAN SQUARES ARE DRAWN AFTER THE PARTICLES AND KEEP THE ZOOM",
                   vec2((float)GAME_WIDTH * 0.5f, HELP_Y - 80.0f), HELP_SIZE, FONT_ALIGN_CENTER, s->old_way ? WARN : AFTER);
    font_draw_text(r, "W S / WHEEL: ZOOM   A D / ARROWS: MOVE   FIRE: BURST   ALT: THE OLD WAY",
                   vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
}

void lab_particles_bot(const LabParticles *s, Input *in, Uint64 tick)
{
    /* Zoom in for three seconds, out for three; drift right, then left. */
    in->axis[AXIS_MOVE_Y] = ((tick / 180) % 2 == 0) ? -0.3f : 0.3f;
    in->axis[AXIS_MOVE_X] = ((tick / 240) % 2 == 0) ? 0.15f : -0.15f;
    /* Burst on each reference square in turn, aiming the pointer at it. */
    const Vec2 aim = camera_to_screen(&s->cam, SQUARES[(tick / 25) % SQUARE_COUNT]);
    in->mouse_x = aim.x;
    in->mouse_y = aim.y;
    in->down[ACTION_FIRE] = (tick % 25) < 2;
    /* The old way for two seconds, once: on at 7 s, off at 9 s. */
    in->down[ACTION_ALT] = (tick >= 420 && tick < 422) || (tick >= 540 && tick < 542);
}
