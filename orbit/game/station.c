/* =============================================================================
 * game/station.c: the station's shape, the swarm on its hull and what hits
 * it (see station.h)
 *
 * The ring in numbers. A point p is at distance rho = sqrt(x^2 + z^2) from
 * the up axis; the nearest point of the ring's centre circle is c = (R x /
 * rho, 0, R z / rho). The tube is every point within r of that circle, so
 * the distance from p to the tube's surface is |p - c| - r. The direction
 * p - c is also the way out of the surface, which is what pushing out
 * needs. Angles: round the ring, theta = atan2(z, x); round the tube,
 * phi = atan2(y, rho - R). A cell's (u, v) is those angles in steps of a
 * turn / HULL_U and a turn / HULL_V, with the ring's own turn taken off.
 * ============================================================================= */

#include "game/station.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"

static const float TURN = 2.0f * SDL_PI_F;   /* a whole turn, radians */

void station_init(Station *s)
{
    SDL_memset(s, 0, sizeof *s);
    spread_init(&s->swarm, HULL_U, HULL_V, true);   /* a torus: both ways wrap */
    s->spread_timer = tune.swarm_step;
    s->pulse = 100.0f;
}

bool station_update(World *w, float dt, float chance)
{
    Station *s = &w->station;
    s->prev_spin = s->spin;
    s->spin += tune.station_spin * dt;
    if (s->spin > TURN) {   /* kept small, so a float keeps its precision; prev_spin moves with it */
        s->spin -= TURN;
        s->prev_spin -= TURN;
    }
    s->pulse += dt;
    s->spread_timer -= dt;
    if (s->spread_timer > 0.0f) return false;
    s->spread_timer += tune.swarm_step;
    if (spread_step(&s->swarm, &w->rng, chance) <= 0) return false;
    s->pulse = 0.0f;
    return true;
}

float station_swarm_share(const Station *s)
{
    return (float)s->swarm.count / (float)(HULL_U * HULL_V);
}

/* The point of the ring's centre circle nearest to p (any point of it for
 * p on the up axis, where every one is as near). */
static Vec3 circle_point(Vec3 p)
{
    const float rho = SDL_sqrtf(p.x * p.x + p.z * p.z);
    if (rho < 0.001f) return vec3(tune.station_ring, 0.0f, 0.0f);
    return vec3(p.x * tune.station_ring / rho, 0.0f, p.z * tune.station_ring / rho);
}

float station_ring_distance(Vec3 p)
{
    return vec3_length(vec3_sub(p, circle_point(p))) - tune.station_tube;
}

Aabb3 station_wall(int k)
{
    const float h = tune.hub_half, d = tune.dock_half, y = tune.hub_height;
    switch (k) {
    case 0:  return aabb3_from_corners(vec3(-h, -y, -h), vec3(-d, y, h));    /* west: the whole side */
    case 1:  return aabb3_from_corners(vec3(d, -y, -h), vec3(h, y, h));      /* east */
    case 2:  return aabb3_from_corners(vec3(-d, -y, -h), vec3(d, y, -d));    /* south: between the two */
    default: return aabb3_from_corners(vec3(-d, -y, d), vec3(d, y, h));      /* north */
    }
}

Capsule3 station_spoke(float spin, int k)
{
    const float a = spin + (float)k * TURN * 0.25f;
    const Vec3 dir = vec3(SDL_cosf(a), 0.0f, SDL_sinf(a));
    return (Capsule3){ vec3_scale(dir, tune.hub_half), vec3_scale(dir, tune.station_ring - tune.station_tube * 0.5f), tune.spoke_radius };
}

bool station_in_dock(Vec3 p)
{
    return SDL_fabsf(p.x) < tune.dock_half && SDL_fabsf(p.z) < tune.dock_half && SDL_fabsf(p.y) < tune.hub_height;
}

/* Takes the part of 'vel' going into a surface with outward normal 'n'
 * away; returns how fast that part was (0 if moving away already). */
static float slide(Vec3 *vel, Vec3 n)
{
    const float into = -vec3_dot(*vel, n);
    if (into <= 0.0f) return 0.0f;
    *vel = vec3_add(*vel, vec3_scale(n, into));
    return into;
}

float station_push(const Station *s, Vec3 *pos, Vec3 *vel, float radius)
{
    float hardest = 0.0f;
    /* The ring: out along the line from the centre circle. */
    const Vec3 c = circle_point(*pos);
    const Vec3 off = vec3_sub(*pos, c);
    const float dist = vec3_length(off), reach = tune.station_tube + radius;
    if (dist < reach && dist > 0.001f) {
        const Vec3 n = vec3_scale(off, 1.0f / dist);
        *pos = vec3_add(c, vec3_scale(n, reach));
        const float into = slide(vel, n);   /* (not inside SDL_max: a macro, it would run slide twice) */
        hardest = SDL_max(hardest, into);
    }
    /* The hub's walls: collide3d's push-out for a ball and a box. */
    for (int k = 0; k < STATION_WALLS; k++) {
        Vec3 push;
        if (!sphere3_resolve_aabb((Sphere3){ *pos, radius }, station_wall(k), &push)) continue;
        *pos = vec3_add(*pos, push);
        const float into = slide(vel, vec3_normalise(push, vec3(0.0f, 1.0f, 0.0f)));
        hardest = SDL_max(hardest, into);
    }
    /* The spokes: out from the nearest point of each one's middle line. */
    for (int k = 0; k < STATION_SPOKES; k++) {
        const Capsule3 sp = station_spoke(s->spin, k);
        const Vec3 near = segment3_closest_point(sp.a, sp.b, *pos);
        const Vec3 d = vec3_sub(*pos, near);
        const float len = vec3_length(d), need = sp.radius + radius;
        if (len >= need || len < 0.001f) continue;
        const Vec3 n = vec3_scale(d, 1.0f / len);
        *pos = vec3_add(near, vec3_scale(n, need));
        const float into = slide(vel, n);
        hardest = SDL_max(hardest, into);
    }
    return hardest;
}

/* The first point of a-b inside the ring's tube, by steps a quarter of the
 * tube's radius long (a shot moves a few metres a tick, so one or two). */
static bool segment_ring(Vec3 a, Vec3 b, float *t_hit)
{
    const float len = vec3_length(vec3_sub(b, a));
    const int steps = SDL_clamp((int)(len / (tune.station_tube * 0.25f)) + 1, 1, 64);
    for (int i = 1; i <= steps; i++) {
        const float t = (float)i / (float)steps;
        if (station_ring_distance(vec3_lerp(a, b, t)) < 0.0f) {
            *t_hit = t;
            return true;
        }
    }
    return false;
}

bool station_segment_hit(const Station *s, Vec3 a, Vec3 b, Vec3 *at, bool *on_ring)
{
    const Ray3 ray = { a, vec3_sub(b, a) };   /* dir = the whole segment, so a hit at t <= 1 is on it */
    float best = 2.0f;
    bool ring = false;
    Hit3 hit;
    for (int k = 0; k < STATION_WALLS; k++) {
        if (ray3_aabb(ray, station_wall(k), &hit) && hit.t <= 1.0f && hit.t < best) best = hit.t;
    }
    for (int k = 0; k < STATION_SPOKES; k++) {
        if (ray3_capsule(ray, station_spoke(s->spin, k), &hit) && hit.t <= 1.0f && hit.t < best) best = hit.t;
    }
    float t = 0.0f;
    if (segment_ring(a, b, &t) && t < best) {
        best = t;
        ring = true;
    }
    if (best > 1.0f) return false;
    *at = vec3_lerp(a, b, best);
    *on_ring = ring;
    return true;
}

/* 'a' turned into 0 .. TURN. */
static float wrap_angle(float a)
{
    a = SDL_fmodf(a, TURN);
    return a < 0.0f ? a + TURN : a;
}

void station_hull_cell(float spin, Vec3 p, int *u, int *v)
{
    const float rho = SDL_sqrtf(p.x * p.x + p.z * p.z);
    const float theta = wrap_angle(SDL_atan2f(p.z, p.x) - spin);
    const float phi = wrap_angle(SDL_atan2f(p.y, rho - tune.station_ring));
    *u = SDL_clamp((int)(theta / TURN * (float)HULL_U), 0, HULL_U - 1);
    *v = SDL_clamp((int)(phi / TURN * (float)HULL_V), 0, HULL_V - 1);
}

Vec3 station_hull_point(float spin, float u, float v, float lift)
{
    const float theta = (u + 0.5f) / (float)HULL_U * TURN + spin, phi = (v + 0.5f) / (float)HULL_V * TURN;
    const float tube = tune.station_tube + lift;
    const float rho = tune.station_ring + tube * SDL_cosf(phi);
    return vec3(rho * SDL_cosf(theta), tube * SDL_sinf(phi), rho * SDL_sinf(theta));
}

Vec3 station_hull_normal(float spin, float u, float v)
{
    const float theta = (u + 0.5f) / (float)HULL_U * TURN + spin, phi = (v + 0.5f) / (float)HULL_V * TURN;
    return vec3(SDL_cosf(phi) * SDL_cosf(theta), SDL_sinf(phi), SDL_cosf(phi) * SDL_sinf(theta));
}
