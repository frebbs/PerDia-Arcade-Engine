/* =============================================================================
 * game/lab_kepler.c: the KEPLER lab (see lab_kepler.h)
 *
 * The system is a table of bodies: each has a parent, a size, a mu (how
 * hard it pulls: G x its mass), its orbit's shape and its well's radius.
 * At the start each orbit's period is worked out from its parent's mu by
 * Kepler's third law (kepler_period_for), so the planets, the moons and
 * the probe all obey the same gravity.
 *
 * A body's place is the sum of its orbit's place and its parents', at the
 * clock's time: nothing about the bodies is kept from one tick to the next
 * but the clock itself. The probe is the opposite: a place and a velocity,
 * stepped through small slices of the system's time (semi-implicit Euler:
 * the velocity first, then the place with the new velocity, which keeps an
 * orbit from slowly spiralling out), pulled by every well it is inside.
 * ============================================================================= */

#include "game/lab_kepler.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "core/rng.h"
#include "render/font.h"
#include "render/neon.h"
#include "render3d/clip3d.h"
#include "render3d/view3d.h"

/* The lab's numbers: lengths in the lab's units, times in system seconds. */
static const double SPEED_MIN     = -2.0;    /* the slowest time: 2^-2, a quarter of real time */
static const double SPEED_MAX     = 5.0;     /* the fastest: 2^5, 32 times */
static const double SPEED_START   = 1.0;
static const double SPEED_RATE    = 1.5;     /* powers of two a second at a full push of MOVE_Y */
static const double SPEED_WHEEL   = 0.25;    /* powers of two a wheel notch */
static const double PROBE_STEP    = 0.02;    /* the longest slice of system time the probe moves in */
static const int    PROBE_SLICES  = 64;      /* the most slices a tick (at the fastest time) */
static const double PROBE_FROM    = 0.75;    /* launched this share of its target's well radius out */
static const double PROBE_SPEED_LO = 0.85;   /* its speed across, as a share of a circle's there */
static const double PROBE_SPEED_HI = 1.1; 
static const double PROBE_INWARD  = 0.05;    /* and towards the target, as a share of the same */
static const double PROBE_LIFE    = 120.0;   /* system seconds before it is let go */
static const double TRAIL_EVERY   = 0.6;     /* system seconds between trail points */
static const float  CAM_TURN      = 1.4f;    /* radians a second at a full push of LOOK */
static const float  CAM_PITCH_MIN = -1.2f;
static const float  CAM_PITCH_MAX = 1.45f;
static const float  CAM_ZOOM      = 90.0f;   /* units a second at a full push of MOVE_X */
static const float  CAM_DIST_MIN  = 40.0f;
static const float  CAM_DIST_MAX  = 280.0f;
static const float  VIEW_FOV      = 1.1f;    /* across the whole screen, radians */
static const float  VIEW_NEAR     = 0.5f;
static const float  VIEW_Y        = 600.0f;  /* the view's middle on the screen (below the header strip) */
static const int    RING_SEGMENTS = 160;
static const float  RING_WIDTH    = 1.6f;
static const float  TEXT_X        = 60.0f;
static const float  TEXT_Y        = 130.0f;
static const float  TEXT_SIZE     = 26.0f;
static const float  HELP_Y        = 975.0f;
static const float  HELP_SIZE     = 22.0f;

/* A body of the system. */
typedef struct KeplerBody {
    const char *name;
    int    parent;               /* index in BODIES; -1 for the star */
    double size;                 /* its radius, drawn and as its well's surface */
    double mu;                   /* how hard it pulls */
    double well;                 /* its well's radius */
    double a, ecc, incline, node, periapsis, phase;   /* its orbit (the period comes from the parent's mu) */
    Color  color;
} KeplerBody;

/* The table: art direction and the lab's numbers, so it stays in code. A
 * parent comes before its moons. Wells may overlap: the smallest that
 * holds the probe names it (kepler_well_find). */
static const KeplerBody BODIES[LAB_KEPLER_BODIES] = {
    { "SOL",   -1, 3.0, 900.0, 140.0, 0.0,  0.0,  0.0,  0.0, 0.0, 0.0,  { 1.0f, 0.8f, 0.35f, 1.0f } },
    { "EMBER",  0, 0.9,   4.0,   3.0, 14.0, 0.05, 0.05, 0.0, 0.0, 0.1,  { 1.0f, 0.45f, 0.3f, 1.0f } },
    { "AZURE",  0, 1.5,  25.0,   6.0, 28.0, 0.2,  0.12, 0.8, 1.0, 0.5,  { 0.3f, 0.7f, 1.0f, 1.0f } },
    { "PIP",    2, 0.4,   0.3,   1.4, 3.2,  0.0,  0.5,  0.3, 0.0, 0.2,  { 0.75f, 0.85f, 1.0f, 1.0f } },
    { "JADE",   0, 2.2,  60.0,  10.0, 48.0, 0.4,  0.25, 2.4, 0.4, 0.7,  { 0.35f, 1.0f, 0.55f, 1.0f } },
    { "MOTE",   4, 0.5,   0.5,   1.5, 4.2,  0.1,  0.2,  0.0, 0.0, 0.0,  { 0.7f, 1.0f, 0.75f, 1.0f } },
    { "SHARD",  4, 0.35,  0.2,   1.3, 7.0,  0.35, 0.9,  1.0, 2.0, 0.6,  { 0.9f, 0.9f, 0.6f, 1.0f } },
    { "WISP",   0, 0.5,   0.1,   2.0, 62.0, 0.85, 0.45, 4.0, 3.5, 0.05, { 0.8f, 0.5f, 1.0f, 1.0f } },
};
static const Color PROBE_COLOR = { 1.0f, 1.0f, 1.0f, 1.0f };
static const Color TEXT_COLOR  = { 0.55f, 0.85f, 1.0f, 1.0f };
static const Color HELP_COLOR  = { 0.5f, 0.65f, 0.8f, 1.0f };

/* A body's place at time t: its orbit's place plus its parents', up the chain. */
static DVec3 body_pos(const LabKepler *s, int id, double t)
{
    DVec3 p = dvec3(0.0, 0.0, 0.0);
    for (int b = id; b >= 0; b = BODIES[b].parent) p = dvec3_add(p, kepler_position(&s->orbits[b], t));
    return p;
}

/* Every body's well at time t, into 'wells' (the caller's array of LAB_KEPLER_BODIES). */
static void wells_at(const LabKepler *s, double t, KeplerWell wells[LAB_KEPLER_BODIES])
{
    for (int i = 0; i < LAB_KEPLER_BODIES; i++) {
        wells[i].centre = body_pos(s, i, t);
        wells[i].radius = BODIES[i].well;
        wells[i].surface = BODIES[i].size;
        wells[i].mu = BODIES[i].mu;
    }
}

void lab_kepler_start(LabKepler *s, Uint64 seed)
{
    (void)seed;   /* the system is fixed; the probes' launches draw from the tick's generator */
    for (int i = 0; i < LAB_KEPLER_BODIES; i++) {
        const KeplerBody *b = &BODIES[i];
        KeplerOrbit *o = &s->orbits[i];
        o->radius = b->a;
        o->ecc = b->ecc;
        o->incline = b->incline;
        o->node = b->node;
        o->periapsis = b->periapsis;
        o->phase = b->phase;
        o->period = b->parent >= 0 ? kepler_period_for(b->a, BODIES[b->parent].mu) : 0.0;
    }
    s->speed_log2 = SPEED_START;
    s->cam_yaw = s->prev_cam_yaw = 0.4f;
    s->cam_pitch = s->prev_cam_pitch = 0.55f;
    s->cam_dist = s->prev_cam_dist = 150.0f;
    s->probe_well = -1;
}

/* A body's velocity at time t: its orbit's plus its parents'. */
static DVec3 body_vel(const LabKepler *s, int id, double t)
{
    DVec3 v = dvec3(0.0, 0.0, 0.0);
    for (int b = id; b >= 0; b = BODIES[b].parent) v = dvec3_add(v, kepler_velocity(&s->orbits[b], t));
    return v;
}

/* A probe sent round a body picked by the generator (any but the star): it
 * starts inside the body's well, moving with the body and across the line
 * to it at about a circle's speed (sqrt(mu / r)), a little inward. So it
 * is named at once and swings round the body, until the star's pull
 * (which it feels too) tears it away, or it strikes the body. */
static void launch_probe(LabKepler *s, const LabTick *t)
{
    const int target = rng_range(t->rng, 1, LAB_KEPLER_BODIES);
    const double angle = (double)rng_float_range(t->rng, 0.0f, 2.0f * SDL_PI_F);
    const double share = (double)rng_float_range(t->rng, (float)PROBE_SPEED_LO, (float)PROBE_SPEED_HI);
    const double lift = (double)rng_float_range(t->rng, -0.3f, 0.3f);
    const double c = SDL_cos(angle), sn = SDL_sin(angle);
    const double from = BODIES[target].well * PROBE_FROM;
    const double circle = SDL_sqrt(BODIES[target].mu / from);
    const DVec3 at = body_pos(s, target, s->sim_time);
    const DVec3 vel = body_vel(s, target, s->sim_time);
    s->probe.x = at.x + from * c;
    s->probe.y = at.y;
    s->probe.z = at.z + from * sn;
    s->prev_probe = s->probe;
    /* The body's own motion; across (-sin, cos: anticlockwise round it), tipped up or down by 'lift'; inward. */
    s->probe_vel.x = vel.x + circle * (-sn * share - c * PROBE_INWARD);
    s->probe_vel.y = vel.y + circle * lift * share;
    s->probe_vel.z = vel.z + circle * (c * share - sn * PROBE_INWARD);
    s->probe_age = 0.0;
    s->trail_head = 0;
    s->trail_count = 0;
    s->trail_timer = 0.0;
    s->probe_well = -1;
    s->probe_active = true;
    s->launches++;
    lab_emit(t, EVT_LAB_PING, 0, (float)GAME_WIDTH * 0.5f);
}

/* Moves the probe through 'span' system seconds from 'from', in slices.
 * Returns false if it struck a body (the body's index in '*hit'). */
static bool move_probe(LabKepler *s, double from, double span, int *hit)
{
    const int slices = SDL_clamp((int)SDL_ceil(span / PROBE_STEP), 1, PROBE_SLICES);
    const double h = span / (double)slices;
    KeplerWell wells[LAB_KEPLER_BODIES];
    for (int k = 0; k < slices; k++) {
        wells_at(s, from + h * (double)k, wells);
        for (int i = 0; i < LAB_KEPLER_BODIES; i++) {
            DVec3 pull;
            if (kepler_well_pull(&wells[i], s->probe, &pull)) {
                s->probe_vel.x += pull.x * h;
                s->probe_vel.y += pull.y * h;
                s->probe_vel.z += pull.z * h;
            }
        }
        s->probe.x += s->probe_vel.x * h;
        s->probe.y += s->probe_vel.y * h;
        s->probe.z += s->probe_vel.z * h;
        for (int i = 0; i < LAB_KEPLER_BODIES; i++) {
            const double dx = s->probe.x - wells[i].centre.x, dy = s->probe.y - wells[i].centre.y;
            const double dz = s->probe.z - wells[i].centre.z;
            if (dx * dx + dy * dy + dz * dz < BODIES[i].size * BODIES[i].size) {
                *hit = i;
                return false;
            }
        }
    }
    return true;
}

/* The probe's tick: moved, its trail grown, its well found; lost when it
 * strikes a body, leaves the star's well or grows old. */
static void update_probe(LabKepler *s, const LabTick *t, double span)
{
    s->prev_probe = s->probe;
    if (!s->probe_active) return;
    int hit = -1;
    const bool alive = move_probe(s, s->prev_sim_time, span, &hit);
    s->probe_age += span;
    s->trail_timer += span;
    if (s->trail_timer >= TRAIL_EVERY) {
        s->trail_timer = 0.0;
        s->trail[s->trail_head] = s->probe;
        s->trail_head = (s->trail_head + 1) % LAB_KEPLER_TRAIL;
        s->trail_count = SDL_min(s->trail_count + 1, (int)LAB_KEPLER_TRAIL);
    }
    KeplerWell wells[LAB_KEPLER_BODIES];
    wells_at(s, s->sim_time, wells);
    const int well = kepler_well_find(wells, LAB_KEPLER_BODIES, s->probe);
    if (well != s->probe_well) {
        s->probe_well = well;
        s->well_changes++;
        if (alive && well > 0) {
            s->well_visits++;
            lab_emit(t, EVT_LAB_PING, well, (float)GAME_WIDTH * 0.5f);
        }
    }
    if (!alive) lab_emit(t, EVT_LAB_BOOM, hit, (float)GAME_WIDTH * 0.5f);
    if (!alive || well < 0 || s->probe_age > PROBE_LIFE) {
        s->probe_active = false;
        s->probe_well = -1;
    }
}

void lab_kepler_update(LabKepler *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_cam_yaw = s->cam_yaw;
    s->prev_cam_pitch = s->cam_pitch;
    s->prev_cam_dist = s->cam_dist;

    /* The time's speed: MOVE_Y is -1 for W (up: faster), the wheel up is faster. */
    s->speed_log2 -= (double)in->move_y * SPEED_RATE * (double)t->dt;
    s->speed_log2 += (double)in->wheel * SPEED_WHEEL;
    s->speed_log2 = SDL_clamp(s->speed_log2, SPEED_MIN, SPEED_MAX);
    const double span = (double)t->dt * SDL_pow(2.0, s->speed_log2);
    s->prev_sim_time = s->sim_time;
    s->sim_time += span;

    /* The camera turns round the star; its angle is kept within a turn. */
    s->cam_yaw += in->axis[AXIS_LOOK_X] * CAM_TURN * t->dt;
    s->cam_pitch = SDL_clamp(s->cam_pitch + in->axis[AXIS_LOOK_Y] * CAM_TURN * t->dt, CAM_PITCH_MIN, CAM_PITCH_MAX);
    s->cam_dist = SDL_clamp(s->cam_dist + in->move_x * CAM_ZOOM * t->dt, CAM_DIST_MIN, CAM_DIST_MAX);
    const float turn = 2.0f * SDL_PI_F;
    if (s->cam_yaw > turn)  { s->cam_yaw -= turn; s->prev_cam_yaw -= turn; }
    if (s->cam_yaw < -turn) { s->cam_yaw += turn; s->prev_cam_yaw += turn; }

    if (input_pressed(in, ACTION_FIRE)) launch_probe(s, t);
    update_probe(s, t, span);
}

/* ---- drawing -------------------------------------------------------------- */

/* The camera between two ticks: looking at the star from its distance. */
static void lab_view(const LabKepler *s, float alpha, View3 *v)
{
    const float yaw = lerpf(s->prev_cam_yaw, s->cam_yaw, alpha);
    const float pitch = lerpf(s->prev_cam_pitch, s->cam_pitch, alpha);
    const float dist = lerpf(s->prev_cam_dist, s->cam_dist, alpha);
    /* Facing 'yaw' and 'pitch' down (view3d.h): the eye is back along that. */
    const Vec3 forward = vec3(SDL_sinf(yaw) * SDL_cosf(pitch), -SDL_sinf(pitch), SDL_cosf(yaw) * SDL_cosf(pitch));
    view3_init(v, vec3_scale(forward, -dist), yaw, pitch, VIEW_FOV, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
               vec2((float)GAME_WIDTH * 0.5f, VIEW_Y), VIEW_NEAR);
}

/* One body: a glow and a ring of its size on the screen; the star a big glow. */
static void draw_body(Renderer *r, const View3 *v, int id, DVec3 at, bool in_well)
{
    Vec2 sp;
    float depth;
    if (!view3_project(v, dvec3_to_vec3(at), &sp, &depth)) return;
    const KeplerBody *b = &BODIES[id];
    const float rad = SDL_max(2.0f, v->focal * (float)b->size / depth);
    if (id == 0) {
        renderer_glow(r, sp, rad * 6.0f, color_scale(b->color, 0.5f));
        renderer_glow(r, sp, rad * 2.0f, b->color);
    } else {
        renderer_glow(r, sp, rad * 3.0f, color_scale(b->color, 0.35f));
    }
    neon_ring(r, sp, rad, 24, 2.0f, b->color);
    if (in_well) {
        /* The well that holds the probe, as a ring of its radius round the body. */
        const float well = v->focal * (float)b->well / depth;
        neon_ring(r, sp, well, 64, 1.5f, color_scale(b->color, 0.6f));
        font_draw_text(r, b->name, vec2(sp.x, sp.y - well - 30.0f), 20.0f, FONT_ALIGN_CENTER, b->color);
    }
}

/* The bodies far to near (eight: a simple insertion sort by depth). */
static void draw_bodies(const LabKepler *s, Renderer *r, const View3 *v, double t)
{
    DVec3 at[LAB_KEPLER_BODIES];
    int order[LAB_KEPLER_BODIES];
    float depth[LAB_KEPLER_BODIES];
    for (int i = 0; i < LAB_KEPLER_BODIES; i++) {
        at[i] = body_pos(s, i, t);
        depth[i] = view3_depth(v, dvec3_to_vec3(at[i]));
        int k = i;
        while (k > 0 && depth[order[k - 1]] < depth[i]) {
            order[k] = order[k - 1];
            k--;
        }
        order[k] = i;
    }
    for (int i = 0; i < LAB_KEPLER_BODIES; i++) {
        const int id = order[i];
        draw_body(r, v, id, at[id], s->probe_active && s->probe_well == id && id > 0);
    }
}

/* The probe: its trail, oldest first, and a bright point. */
static void draw_probe(const LabKepler *s, Renderer *r, const View3 *v, float alpha)
{
    if (!s->probe_active) return;
    const int oldest = (s->trail_head - s->trail_count + LAB_KEPLER_TRAIL) % LAB_KEPLER_TRAIL;
    const DVec3 now = dvec3_lerp(s->prev_probe, s->probe, (double)alpha);
    for (int i = 0; i < s->trail_count; i++) {
        const DVec3 a = s->trail[(oldest + i) % LAB_KEPLER_TRAIL];
        const DVec3 b = i + 1 < s->trail_count ? s->trail[(oldest + i + 1) % LAB_KEPLER_TRAIL] : now;
        const float fade = 0.15f + 0.6f * (float)(i + 1) / (float)s->trail_count;
        view3_line(r, v, dvec3_to_vec3(a), dvec3_to_vec3(b), 1.5f, color_scale(PROBE_COLOR, fade));
    }
    Vec2 sp;
    if (view3_project(v, dvec3_to_vec3(now), &sp, NULL)) {
        renderer_glow(r, sp, 18.0f, color_scale(PROBE_COLOR, 0.6f));
        neon_ngon(r, sp, 7.0f, 4, 0.0f, 2.0f, PROBE_COLOR);
    }
}

static void draw_words(const LabKepler *s, Renderer *r)
{
    char text[96];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "TIME X%.2f   T %.0f S", SDL_pow(2.0, s->speed_log2), s->sim_time);
    font_draw_text(r, text, vec2(TEXT_X, TEXT_Y), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT_COLOR);
    if (s->probe_active) {
        const double speed = SDL_sqrt(s->probe_vel.x * s->probe_vel.x + s->probe_vel.y * s->probe_vel.y +
                                      s->probe_vel.z * s->probe_vel.z);
        snprintf(text, sizeof text, "PROBE %d IN THE WELL OF %s   SPEED %.2f", s->launches,
                 s->probe_well >= 0 ? BODIES[s->probe_well].name : "NOTHING", speed);
    } else {
        snprintf(text, sizeof text, "FIRE: LAUNCH A PROBE");
    }
    font_draw_text(r, text, vec2(TEXT_X, TEXT_Y + TEXT_SIZE * 1.6f), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT_COLOR);
    font_draw_text(r, "ARROWS: TURN   W/S OR WHEEL: TIME   A/D: NEAR/FAR   FIRE: PROBE",
                   vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, HELP_COLOR);
}

void lab_kepler_draw(const LabKepler *s, Renderer *r, float alpha, float time)
{
    (void)time;   /* the system's own clock is in the state */
    View3 v;
    lab_view(s, alpha, &v);
    const double t = s->prev_sim_time + (s->sim_time - s->prev_sim_time) * (double)alpha;
    /* The rings first, dim, each round its parent's place now. */
    for (int i = 1; i < LAB_KEPLER_BODIES; i++) {
        const Vec3 parent = dvec3_to_vec3(body_pos(s, BODIES[i].parent, t));
        kepler_draw_orbit(r, &v, &s->orbits[i], parent, RING_SEGMENTS, RING_WIDTH, color_scale(BODIES[i].color, 0.35f));
    }
    draw_probe(s, r, &v, alpha);
    draw_bodies(s, r, &v, t);
    draw_words(s, r);
}

void lab_kepler_bot(const LabKepler *s, Input *in, Uint64 tick)
{
    /* The camera swings one way and back, and tips now and then. */
    in->axis[AXIS_LOOK_X] = ((tick / 400) % 2 == 0) ? 0.35f : -0.25f;
    in->axis[AXIS_LOOK_Y] = ((tick / 260) % 4 == 1) ? 0.3f : (((tick / 260) % 4 == 3) ? -0.3f : 0.0f);
    /* The time: faster for a while, then slower, then left alone. */
    const Uint64 phase = (tick / 150) % 4;
    in->axis[AXIS_MOVE_Y] = phase == 0 ? -0.6f : (phase == 2 ? 0.5f : 0.0f);
    /* A probe when there is none, after a short wait. */
    in->down[ACTION_FIRE] = !s->probe_active && (tick % 90) < 2;
}
