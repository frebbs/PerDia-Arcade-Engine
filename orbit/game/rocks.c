/* =============================================================================
 * game/rocks.c: the rocks (see rocks.h)
 * ============================================================================= */

#include "game/rocks.h"

#include <SDL3/SDL.h>
#include "core/config.h"   /* GAME_TICK_DT */
#include "core/tuning.h"
#include "game/loot.h"
#include "game/shapes.h"
#include "game/station.h"
#include "physics/collide3d.h"

static const Color DUST = { 0.6f, 0.55f, 0.75f, 1.0f };

float rocks_radius(int size)
{
    return tune.rock_size * (float)SDL_clamp(size, 1, 3);
}

int rocks_alive(const World *w)
{
    int n = 0;
    for (int i = 0; i < ROCK_MAX; i++) n += w->rocks[i].active ? 1 : 0;
    return n;
}

/* A direction of length 1 from the rules' randomness. */
static Vec3 random_direction(World *w)
{
    const Vec3 d = vec3(rng_float_range(&w->rng, -1.0f, 1.0f), rng_float_range(&w->rng, -1.0f, 1.0f), rng_float_range(&w->rng, -1.0f, 1.0f));
    return vec3_normalise(d, vec3(0.0f, 1.0f, 0.0f));
}

/* A rock of 'size' at 'pos' moving at 'vel', tumbling its own way. */
static bool add_rock(World *w, int size, Vec3 pos, Vec3 vel)
{
    for (int i = 0; i < ROCK_MAX; i++) {
        Rock *r = &w->rocks[i];
        if (r->active) continue;
        const float rate = rng_float_range(&w->rng, 0.2f, 1.0f) * tune.rock_tumble / (float)size;
        *r = (Rock){
            .active = true, .size = size, .hp = tune.rock_hp * size, .shape = rng_range(&w->rng, 0, ROCK_SHAPES),
            .pos = pos, .prev_pos = pos, .vel = vel,
            .q = quat_from_axis_angle(random_direction(w), rng_float_range(&w->rng, 0.0f, 6.0f)),
            /* The turn of ONE tick about the rock's own axis: multiplied
             * on the right of q every tick, it tumbles at 'rate' rad/s. */
            .spin = quat_from_axis_angle(random_direction(w), rate * GAME_TICK_DT),
        };
        r->prev_q = r->q;
        return true;
    }
    return false;
}

/* A big rock somewhere in the shell between the ring and the patrol's edge. */
static void add_far_rock(World *w, float inner, float outer)
{
    const Vec3 d = random_direction(w);
    const Vec3 flat = vec3_normalise(vec3(d.x, d.y * 0.4f, d.z), vec3(1.0f, 0.0f, 0.0f));
    const Vec3 pos = vec3_scale(flat, rng_float_range(&w->rng, inner, outer));
    add_rock(w, rng_range(&w->rng, 2, 4), pos, vec3_scale(random_direction(w), rng_float_range(&w->rng, 0.3f, 1.0f) * tune.rock_drift));
}

void rocks_fill(World *w)
{
    for (int i = 0; i < ROCK_MAX; i++) w->rocks[i].active = false;
    for (int k = 0; k < tune.rock_count; k++) add_far_rock(w, tune.station_ring * 1.5f, tune.patrol_radius * 0.9f);
}

/* The fighter and a rock that overlap: pushed apart, bounced, and the
 * fighter hurt by how hard they met. */
static void knock_fighter(World *w, Rock *r)
{
    Fighter *f = &w->fighter;
    if (!f->alive) return;
    Vec3 push;
    const Sphere3 me = { f->pos, ship_def(w->ship)->radius };
    if (!sphere3_resolve_sphere(me, (Sphere3){ r->pos, rocks_radius(r->size) }, &push)) return;
    f->pos = vec3_add(f->pos, push);
    const Vec3 n = vec3_normalise(push, vec3(0.0f, 1.0f, 0.0f));
    const float into = vec3_dot(vec3_sub(r->vel, f->vel), n);   /* how fast they close along the line between them */
    if (into <= 0.0f) return;
    f->vel = vec3_add(f->vel, vec3_scale(n, into * (1.0f + tune.rock_bounce)));
    r->vel = vec3_sub(r->vel, vec3_scale(n, into * 0.2f / (float)r->size));
    if (into > tune.crash_speed) world_hurt_fighter(w, SDL_min((into - tune.crash_speed) * tune.crash_damage, tune.crash_damage_max), FOE_KIND_COUNT);
}

void rocks_update(World *w, float dt)
{
    for (int i = 0; i < ROCK_MAX; i++) {
        Rock *r = &w->rocks[i];
        if (!r->active) continue;
        r->prev_pos = r->pos;
        r->prev_q = r->q;
        if (r->flash > 0.0f) r->flash -= dt;
        r->q = quat_normalise(quat_mul(r->q, r->spin));
        r->pos = vec3_add(r->pos, vec3_scale(r->vel, dt));
        if (station_push(&w->station, &r->pos, &r->vel, rocks_radius(r->size)) > 0.0f) r->vel = vec3_scale(r->vel, -0.5f);
        if (vec3_length(r->pos) > tune.patrol_radius * 1.15f) {   /* drifted far out: back in on the other side */
            r->pos = r->prev_pos = vec3_scale(r->pos, -0.9f);
        }
        knock_fighter(w, r);
    }
    if (rocks_alive(w) < tune.rock_count / 2) add_far_rock(w, tune.patrol_radius * 0.85f, tune.patrol_radius);
}

bool rocks_hit(World *w, int i, int damage, Vec3 at)
{
    if (i < 0 || i >= ROCK_MAX || !w->rocks[i].active) return false;
    Rock *r = &w->rocks[i];
    r->hp -= damage;
    r->flash = 0.08f;
    if (r->hp > 0) return false;
    const Rock was = *r;   /* a copy: the slot is freed (and may be reused) before the pieces are made */
    r->active = false;
    particles3_explosion(&w->fx, was.pos, DUST, rocks_radius(was.size) * 0.5f, 10 + 8 * was.size);
    world_emit(w, EVT_ROCK_BROKEN, was.size, at);
    world_add_score(w, tune.score_rock * (4 - was.size), at);
    if (was.size > 1) {
        const Vec3 apart = vec3_scale(random_direction(w), tune.rock_split_speed);
        add_rock(w, was.size - 1, vec3_add(was.pos, vec3_scale(apart, 0.3f)), vec3_add(was.vel, apart));
        add_rock(w, was.size - 1, vec3_sub(was.pos, vec3_scale(apart, 0.3f)), vec3_sub(was.vel, apart));
    } else if (rng_float01(&w->rng) < tune.cell_chance) {
        loot_drop_cell(w, was.pos, vec3_scale(was.vel, 0.5f));
    }
    return true;
}
