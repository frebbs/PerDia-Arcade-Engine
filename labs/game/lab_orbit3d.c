/* =============================================================================
 * game/lab_orbit3d.c: the ORBIT 3D lab (see lab_orbit3d.h)
 *
 * The planet is at the origin of the lab's space and everything moves in
 * its plane y = 0 (kepler.h's plane for an orbit with no tilt), seen from
 * above: a place (x, z) is drawn at the screen point (CX + x, CY - z), so
 * an orbit that runs from +x towards +z goes round anticlockwise on the
 * screen. The sun lies towards -x, to the left; the shadow falls to the
 * right.
 *
 * The planet's pull is set by the body's orbit: the mu that makes a circle
 * of BODY_ORBIT take BODY_PERIOD seconds (kepler_mu_for_period). The ghost
 * is that circle as a KeplerOrbit; the body starts on it (its state at
 * t = 0, orbit_body_from_kepler) and is then left to the integrator. The
 * craft starts the same way on a wider circle and is pushed by the
 * controls; the orbit it is on is worked out again from its place and
 * velocity every frame it is drawn (orbit_kepler_from_state).
 * ============================================================================= */

#include "game/lab_orbit3d.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: lengths in the lab's units (a unit is a pixel on the
 * screen), times in seconds. */
static const double PLANET_RADIUS = 110.0;
static const double BODY_ORBIT    = 250.0;   /* the body's circle */
static const double BODY_PERIOD   = 16.0;
static const double CRAFT_ORBIT   = 360.0;   /* the craft's circle at the start */
static const double CRAFT_PHASE   = 0.85;    /* how far round it starts: below and right, just short of the shadow */
static const double PUSH          = 12.0;    /* the craft's thrust, units a second, a second */
static const double CRAFT_REACH   = 1400.0;  /* farther than this from the planet: it starts again */
/* The sun's angular radius, radians: about 11 degrees across, some twenty
 * times the sun seen from a planet like ours, so the soft edge is wide
 * enough to see. */
static const double SUN_RADIUS    = 0.1;
static const DVec3  SUN_DIR       = { -1.0, 0.0, 0.0 };   /* towards the sun: the left */
static const double SHADOW_LENGTH = 880.0;   /* how far behind the planet the cone is drawn */
static const float  CX            = 960.0f;  /* the planet's centre on the screen */
static const float  CY            = 570.0f;
static const float  ARROW         = 34.0f;   /* the length of the body's frame arrows */
static const float  TEXT_X        = 60.0f;
static const float  TEXT_Y        = 130.0f;
static const float  TEXT_SIZE     = 24.0f;
static const float  HELP_Y        = 1000.0f;
static const float  HELP_SIZE     = 22.0f;
enum { ORBIT_POINTS = 96 };                  /* the pieces of a drawn orbit (an enum: it sizes an array) */
static const Uint64 BOT_CYCLE     = 480;     /* ticks of one push one way and one the other */
static const Uint64 BOT_PRO_AT    = 120;     /* the prograde push's first tick in the cycle */
static const Uint64 BOT_RETRO_AT  = 360;     /* the retrograde push's */
static const Uint64 BOT_PUSH      = 60;      /* ticks each push lasts */

static const Color PLANET_COLOR   = { 0.95f, 0.55f, 0.3f, 1.0f };
static const Color SUN_COLOR      = { 1.0f, 0.85f, 0.4f, 1.0f };
static const Color UMBRA_COLOR    = { 0.12f, 0.14f, 0.3f, 0.75f };
static const Color PENUMBRA_COLOR = { 0.08f, 0.1f, 0.2f, 0.5f };
static const Color EDGE_COLOR     = { 0.3f, 0.35f, 0.6f, 1.0f };
static const Color BODY_COLOR     = { 0.35f, 1.0f, 0.6f, 1.0f };
static const Color GHOST_COLOR    = { 0.35f, 1.0f, 0.6f, 0.45f };
static const Color CRAFT_COLOR    = { 0.4f, 0.8f, 1.0f, 1.0f };
static const Color PUSH_COLOR     = { 1.0f, 0.6f, 0.25f, 1.0f };
static const Color TEXT_COLOR     = { 0.55f, 0.85f, 1.0f, 1.0f };
static const Color HELP_COLOR     = { 0.5f, 0.65f, 0.8f, 1.0f };

/* The craft at its start: on its circle, at CRAFT_PHASE of the way round. */
static OrbitBody craft_start(double mu)
{
    const KeplerOrbit o = { .radius = CRAFT_ORBIT, .period = kepler_period_for(CRAFT_ORBIT, mu), .phase = CRAFT_PHASE };
    return orbit_body_from_kepler(&o, 0.0);
}

void lab_orbit3d_start(LabOrbit3d *s, Uint64 seed)
{
    (void)seed;   /* nothing here is random */
    s->mu = kepler_mu_for_period(BODY_ORBIT, BODY_PERIOD);
    s->ghost = (KeplerOrbit){ .radius = BODY_ORBIT, .period = BODY_PERIOD };
    s->body = orbit_body_from_kepler(&s->ghost, 0.0);
    s->craft = craft_start(s->mu);
    s->craft_light = 1.0f;
}

/* The craft's tick: pushed along or against its velocity while a control
 * is held, then stepped; a craft that struck the planet or flew off
 * starts again. */
static void update_craft(LabOrbit3d *s, const LabTick *t, double dt)
{
    const bool pro = input_down(t->in, ACTION_FIRE), retro = input_down(t->in, ACTION_ALT);
    s->push = pro == retro ? 0 : (pro ? 1 : -1);
    const DVec3 along = dvec3_normalise(s->craft.vel, dvec3(0.0, 0.0, 0.0));
    const DVec3 push = dvec3_scale(along, PUSH * (double)s->push);
    if (s->push != 0) s->push_ticks++;
    s->craft.prev_pos = s->craft.pos;
    s->craft.prev_vel = s->craft.vel;
    orbit_step(&s->craft.pos, &s->craft.vel, push, s->mu, dt);
    const double r = dvec3_length(s->craft.pos);
    if (r < PLANET_RADIUS || r > CRAFT_REACH) {
        lab_emit(t, EVT_LAB_BOOM, s->restarts, CX + (float)s->craft.pos.x);
        s->craft = craft_start(s->mu);
        s->restarts++;
    }
    s->craft_light = orbit_sunlight(s->craft.pos, SUN_DIR, PLANET_RADIUS, SUN_RADIUS);
    if (s->craft_light <= 0.0f) s->shadow_ticks++;
    else if (s->craft_light < 1.0f) s->penumbra_ticks++;
}

void lab_orbit3d_update(LabOrbit3d *s, const LabTick *t)
{
    const double dt = (double)t->dt;
    s->prev_time = s->time;
    s->time += dt;
    /* The body: stepped, then measured against where the clock puts it. */
    orbit_body_step(&s->body, s->mu, dt);
    const double drift = dvec3_distance(s->body.pos, kepler_position(&s->ghost, s->time));
    s->worst_drift = SDL_max(s->worst_drift, drift);
    update_craft(s, t, dt);
}

/* ---- drawing -------------------------------------------------------------- */

/* A place of the orbits' plane on the screen (seen from above: y is dropped). */
static Vec2 to_screen(DVec3 p)
{
    return vec2(CX + (float)p.x, CY - (float)p.z);
}

/* A filled four-sided piece, as two triangles. */
static void quad(Renderer *r, Vec2 a, Vec2 b, Vec2 c, Vec2 d, Color color)
{
    renderer_triangle(r, a, b, c, color);
    renderer_triangle(r, a, c, d, color);
}

/* The shadow behind the planet: the dark core (the umbra) narrows by the
 * sun's angular radius a unit behind, the soft edge (the penumbra) widens
 * by as much; orbit_sunlight's model, drawn to SHADOW_LENGTH. */
static void draw_shadow(Renderer *r)
{
    const float R = (float)PLANET_RADIUS, L = (float)SHADOW_LENGTH;
    const float inner = SDL_max(0.0f, R - L * (float)SUN_RADIUS), outer = R + L * (float)SUN_RADIUS;
    const Vec2 top = vec2(CX, CY - R), bottom = vec2(CX, CY + R);
    quad(r, top, vec2(CX + L, CY - inner), vec2(CX + L, CY + inner), bottom, UMBRA_COLOR);
    renderer_triangle(r, top, vec2(CX + L, CY - outer), vec2(CX + L, CY - inner), PENUMBRA_COLOR);
    renderer_triangle(r, bottom, vec2(CX + L, CY + inner), vec2(CX + L, CY + outer), PENUMBRA_COLOR);
    renderer_line(r, top, vec2(CX + L, CY - outer), 1.5f, EDGE_COLOR);
    renderer_line(r, bottom, vec2(CX + L, CY + outer), 1.5f, EDGE_COLOR);
    renderer_line(r, top, vec2(CX + L, CY - inner), 1.5f, EDGE_COLOR);
    renderer_line(r, bottom, vec2(CX + L, CY + inner), 1.5f, EDGE_COLOR);
}

/* An orbit as a closed line of ORBIT_POINTS pieces round the planet. */
static void draw_orbit(Renderer *r, const KeplerOrbit *o, Color color)
{
    DVec3 pts[ORBIT_POINTS];
    const int n = kepler_points(o, pts, ORBIT_POINTS);
    for (int i = 0; i < n; i++) {
        renderer_line(r, to_screen(pts[i]), to_screen(pts[(i + 1) % n]), 1.5f, color);
    }
}

/* The body, its ghost and the body's locked frame (up and along). */
static void draw_body(const LabOrbit3d *s, Renderer *r, float alpha)
{
    const double t = s->prev_time + (s->time - s->prev_time) * (double)alpha;
    const Vec2 ghost = to_screen(kepler_position(&s->ghost, t));
    neon_ring(r, ghost, 15.0f, 16, 1.5f, GHOST_COLOR);
    const DVec3 pos = orbit_body_pos_at(&s->body, alpha);
    const float light = orbit_sunlight(pos, SUN_DIR, PLANET_RADIUS, SUN_RADIUS);
    const Color c = color_scale(BODY_COLOR, 0.2f + 0.8f * light);
    const Vec2 at = to_screen(pos);
    renderer_glow(r, at, 22.0f, color_scale(c, 0.5f));
    neon_ngon(r, at, 8.0f, 4, 0.0f, 2.0f, c);
    const Basis3 b = orbit_locked_basis(pos, orbit_body_vel_at(&s->body, alpha));
    neon_line(r, at, vec2(at.x + b.up.x * ARROW, at.y - b.up.z * ARROW), 1.5f, c);
    neon_line(r, at, vec2(at.x + b.right.x * ARROW, at.y - b.right.z * ARROW), 1.5f, color_scale(c, 0.6f));
}

/* The craft: a triangle pointing along its velocity, dimmed by the shadow,
 * with a flame while it is pushed; and the orbit it is on now. */
static void draw_craft(const LabOrbit3d *s, Renderer *r, float alpha)
{
    const KeplerOrbit now = orbit_kepler_from_state(s->craft.pos, s->craft.vel, s->mu, 0.0);
    draw_orbit(r, &now, color_scale(CRAFT_COLOR, 0.35f));
    const DVec3 pos = orbit_body_pos_at(&s->craft, alpha), vel = orbit_body_vel_at(&s->craft, alpha);
    const float light = orbit_sunlight(pos, SUN_DIR, PLANET_RADIUS, SUN_RADIUS);
    const Color c = color_scale(CRAFT_COLOR, 0.15f + 0.85f * light);
    const Vec2 at = to_screen(pos);
    const float heading = SDL_atan2f(-(float)vel.z, (float)vel.x);   /* on the screen, y down */
    renderer_glow(r, at, 26.0f, color_scale(c, 0.4f));
    neon_ngon(r, at, 12.0f, 3, heading, 2.0f, c);
    if (s->push != 0) {
        /* The flame on the side the push comes from. */
        const float way = s->push > 0 ? heading + SDL_PI_F : heading;
        neon_line(r, at, vec2(at.x + SDL_cosf(way) * 26.0f, at.y + SDL_sinf(way) * 26.0f), 3.0f, PUSH_COLOR);
    }
}

static void draw_words(const LabOrbit3d *s, Renderer *r)
{
    char text[112];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "BODY  PERIOD %.1f S   SPEED %.1f   FROM ITS GHOST %.4f", s->ghost.period,
             dvec3_length(s->body.vel), dvec3_distance(s->body.pos, kepler_position(&s->ghost, s->time)));
    font_draw_text(r, text, vec2(TEXT_X, TEXT_Y), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT_COLOR);
    const KeplerOrbit now = orbit_kepler_from_state(s->craft.pos, s->craft.vel, s->mu, 0.0);
    const char *light = s->craft_light >= 1.0f ? "SUNLIT" : (s->craft_light <= 0.0f ? "SHADOW" : "PENUMBRA");
    char period[24];
    if (now.period > 0.0) snprintf(period, sizeof period, "%.1f S", now.period);
    else snprintf(period, sizeof period, "OPEN");
    snprintf(text, sizeof text, "CRAFT PERIOD %s   SPEED %.1f   %s %.0f%%", period, dvec3_length(s->craft.vel), light,
             (double)s->craft_light * 100.0);
    font_draw_text(r, text, vec2(TEXT_X, TEXT_Y + TEXT_SIZE * 1.6f), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT_COLOR);
    font_draw_text(r, "SUN", vec2(80.0f, CY - 50.0f), TEXT_SIZE, FONT_ALIGN_LEFT, SUN_COLOR);
    font_draw_text(r, "FIRE: PUSH PROGRADE   ALT: PUSH RETROGRADE", vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE,
                   FONT_ALIGN_CENTER, HELP_COLOR);
}

void lab_orbit3d_draw(const LabOrbit3d *s, Renderer *r, float alpha, float time)
{
    (void)time;   /* the lab's own clock is in the state */
    draw_shadow(r);
    renderer_glow(r, vec2(100.0f, CY), 60.0f, color_scale(SUN_COLOR, 0.5f));   /* the sun, far off to the left */
    const Vec2 centre = vec2(CX, CY);
    renderer_glow(r, centre, (float)PLANET_RADIUS * 1.4f, color_scale(PLANET_COLOR, 0.25f));
    neon_ring(r, centre, (float)PLANET_RADIUS, 64, 2.5f, PLANET_COLOR);
    draw_orbit(r, &s->ghost, color_scale(BODY_COLOR, 0.3f));
    draw_body(s, r, alpha);
    draw_craft(s, r, alpha);
    draw_words(s, r);
}

void lab_orbit3d_bot(const LabOrbit3d *s, Input *in, Uint64 tick)
{
    (void)s;
    const Uint64 at = tick % BOT_CYCLE;
    in->down[ACTION_FIRE] = at >= BOT_PRO_AT && at < BOT_PRO_AT + BOT_PUSH;
    in->down[ACTION_ALT] = at >= BOT_RETRO_AT && at < BOT_RETRO_AT + BOT_PUSH;
}
