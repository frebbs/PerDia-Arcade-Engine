/* =============================================================================
 * game/foes.c: the foes' flying, firing and falling (see foes.h)
 * ============================================================================= */

#include "game/foes.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/arms.h"
#include "game/loot.h"
#include "game/shapes.h"
#include "game/station.h"

static const Color BOLT_FLASH = { 1.0f, 0.35f, 0.3f, 1.0f };

float foes_radius(FoeKind kind)
{
    switch (kind) {
    case FOE_BOMBER: return tune.bomber_size * 1.6f;
    case FOE_MINE:   return tune.mine_size * 1.3f;
    case FOE_RAIDER:
    case FOE_KIND_COUNT:
    default:         return tune.raider_size * 1.4f;
    }
}

/* How much harder the wave is: 0 at the start, rising (core/difficulty.h). */
static float pressure(const World *w)
{
    return wave_pressure(w->wave, w->difficulty);
}

/* A point on a sphere of 'radius' round the origin, in a band about the
 * ring's plane (|y| up to 'band' of it), from the rules' randomness. */
static Vec3 random_around(World *w, float radius, float band)
{
    const float a = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F);
    const float y = rng_float_range(&w->rng, -band, band);
    const float flat = SDL_sqrtf(SDL_max(0.0f, 1.0f - y * y));
    return vec3(SDL_cosf(a) * flat * radius, y * radius, SDL_sinf(a) * flat * radius);
}

static Foe *free_slot(World *w)
{
    for (int i = 0; i < FOE_MAX; i++) {
        if (!w->foes[i].active) return &w->foes[i];
    }
    return NULL;
}

bool foes_spawn(World *w, FoeKind kind)
{
    Foe *f = free_slot(w);
    if (f == NULL) return false;
    *f = (Foe){ .active = true, .kind = kind, .armed = -1.0f };   /* a compound literal: every other field zero */
    f->serial = ++w->foe_serial;   /* never 0, and never the number of the foe that had this slot before */
    if (kind == FOE_MINE) {
        f->pos = random_around(w, tune.station_ring * rng_float_range(&w->rng, 1.3f, 2.2f), 0.35f);
        f->vel = vec3_scale(random_around(w, 1.0f, 1.0f), tune.mine_drift);
        f->hp = tune.mine_hp;
    } else {
        f->pos = random_around(w, tune.foe_spawn_radius, 0.4f);
        f->hp = kind == FOE_BOMBER ? tune.bomber_hp : tune.raider_hp;
        const int u = rng_range(&w->rng, 0, HULL_U), v = rng_range(&w->rng, 0, HULL_V);
        f->goal = station_hull_point(0.0f, (float)u, (float)v, 0.0f);   /* turned with the ring as it flies (foe_goal) */
        f->heading = vec3_normalise(vec3_scale(f->pos, -1.0f), vec3(0.0f, 0.0f, 1.0f));
        f->fire_cooldown = tune.raider_fire_gap;
    }
    f->prev_pos = f->pos;
    f->prev_heading = f->heading;
    return true;
}

/* Turns 'f' a share of the way towards 'want' (length 1), banking into the turn. */
static void turn_towards(Foe *f, Vec3 want, float rate, float dt)
{
    const Vec3 before = f->heading;
    f->heading = vec3_turn_towards(before, want, rate, dt, before);   /* render3d/math3d.h */
    const float side = vec3_dot(vec3_cross(before, f->heading), vec3(0.0f, 1.0f, 0.0f)) / SDL_max(dt, 0.0001f);
    f->bank = lerpf(f->bank, clampf(side * tune.foe_bank, -1.2f, 1.2f), SDL_min(1.0f, 4.0f * dt));
}

/* 'want' bent away from the station when the way ahead runs into it. */
static Vec3 avoid_station(const Foe *f, Vec3 want)
{
    const Vec3 ahead = vec3_add(f->pos, vec3_scale(f->heading, tune.foe_look_ahead));
    if (station_ring_distance(ahead) < tune.foe_clearance) {
        const float rho = SDL_sqrtf(ahead.x * ahead.x + ahead.z * ahead.z);
        const Vec3 c = rho > 0.001f ? vec3(ahead.x * tune.station_ring / rho, 0.0f, ahead.z * tune.station_ring / rho) : vec3(0.0f, 0.0f, 0.0f);
        want = vec3_add(want, vec3_scale(vec3_normalise(vec3_sub(ahead, c), vec3(0.0f, 1.0f, 0.0f)), 2.0f));
    }
    if (vec3_length(ahead) < tune.hub_half * 2.0f) want = vec3_add(want, vec3_scale(vec3_normalise(ahead, vec3(0.0f, 1.0f, 0.0f)), 2.0f));
    return vec3_normalise(want, f->heading);
}

static void raider_fire(World *w, Foe *f, Vec3 to_fighter, float dist)
{
    const Fighter *p = &w->fighter;
    if (f->fire_cooldown > 0.0f || !p->alive || dist > tune.raider_fire_range) return;
    if (vec3_dot(f->heading, vec3_scale(to_fighter, 1.0f / SDL_max(dist, 0.001f))) < SDL_cosf(tune.raider_fire_cone)) return;
    const Vec3 from = vec3_add(f->pos, vec3_scale(f->heading, tune.raider_size * 2.0f));
    const Aim3Shot shot = { tune.bolt_speed, 0.0f, tune.bolt_life };   /* no gravity: the lead is all it solves */
    Vec3 dir;
    if (!aim3_solution(from, f->vel, p->pos, p->vel, shot, &dir)) return;
    /* Not quite perfect: a little off the solved lead, so a bolt can be dodged. */
    const Vec3 off = vec3(rng_float_range(&w->rng, -1.0f, 1.0f), rng_float_range(&w->rng, -1.0f, 1.0f), rng_float_range(&w->rng, -1.0f, 1.0f));
    dir = vec3_normalise(vec3_add(dir, vec3_scale(off, tune.raider_aim_spread)), dir);
    if (arms_fire_bolt(w, from, vec3_add(f->vel, vec3_scale(dir, tune.bolt_speed)))) {
        f->fire_cooldown = tune.raider_fire_gap / (1.0f + tune.raider_fire_gain * pressure(w));
        Particle3 *flash = particle3_spawn(&w->fx, PARTICLE3_GLOW, from);
        if (flash != NULL) {
            flash->color = color_scale(BOLT_FLASH, 2.0f);
            flash->size = tune.raider_size * 0.8f;
            flash->life = 0.12f;
        }
    }
}

static void raider_update(World *w, Foe *f, float dt)
{
    const Fighter *p = &w->fighter;
    const Vec3 to = vec3_sub(p->pos, f->pos);
    const float dist = vec3_length(to);
    Vec3 want;
    if (p->alive && dist < tune.raider_sight) {
        /* At a point ahead of the fighter; away again when too close. */
        const Vec3 lead = vec3_add(p->pos, vec3_scale(p->vel, tune.raider_lead));
        want = vec3_normalise(vec3_sub(lead, f->pos), f->heading);
        if (dist < tune.raider_close) want = vec3_normalise(vec3_add(vec3_scale(want, -1.0f), vec3_cross(want, vec3(0.0f, 1.0f, 0.0f))), f->heading);
    } else {
        /* Round the station, a little outside the ring. */
        const Vec3 round = vec3_cross(vec3(0.0f, 1.0f, 0.0f), vec3_normalise(f->pos, vec3(1.0f, 0.0f, 0.0f)));
        const Vec3 orbit = vec3_scale(vec3_normalise(vec3(f->pos.x, 0.0f, f->pos.z), vec3(1.0f, 0.0f, 0.0f)), tune.station_ring * 1.6f);
        want = vec3_normalise(vec3_add(round, vec3_scale(vec3_sub(orbit, f->pos), 0.002f)), f->heading);
    }
    turn_towards(f, avoid_station(f, want), tune.raider_turn, dt);
    f->vel = vec3_scale(f->heading, tune.raider_speed * (1.0f + tune.foe_speed_gain * pressure(w)));
    raider_fire(w, f, to, dist);
}

static void bomber_update(World *w, Foe *f, float dt)
{
    /* Its cell turns with the ring: aim at where it is now. */
    const Vec3 goal = vec3(f->goal.x * SDL_cosf(w->station.spin) - f->goal.z * SDL_sinf(w->station.spin), f->goal.y,
                           f->goal.x * SDL_sinf(w->station.spin) + f->goal.z * SDL_cosf(w->station.spin));
    turn_towards(f, vec3_normalise(vec3_sub(goal, f->pos), f->heading), tune.bomber_turn, dt);
    f->vel = vec3_scale(f->heading, tune.bomber_speed * (1.0f + tune.foe_speed_gain * pressure(w)));
    if (station_ring_distance(f->pos) > tune.bomber_size * 1.5f) return;
    /* There: it seeds the swarm round the cell it struck, and is spent. */
    int u = 0, v = 0, taken = 0;
    station_hull_cell(w->station.spin, f->pos, &u, &v);
    for (int k = 0; k < tune.bomber_seeds; k++) {
        const int du = k == 0 ? 0 : rng_range(&w->rng, -1, 2), dv = k == 0 ? 0 : rng_range(&w->rng, -1, 2);
        taken += spread_take(&w->station.swarm, (u + du + HULL_U) % HULL_U, (v + dv + HULL_V) % HULL_V) ? 1 : 0;
    }
    world_emit(w, EVT_HULL_SEEDED, taken, f->pos);
    speech_say(&w->radio, "SPINDLE: HULL BREACH. THE SWARM IS ON THE RING", tune.radio_time);
    particles3_explosion(&w->fx, f->pos, shapes_foe_color(FOE_BOMBER), tune.bomber_size, 24);
    shake_add(&w->shake, tune.trauma_seed, 1.0f);
    f->active = false;
}

static void mine_blow(World *w, Foe *f)
{
    particles3_explosion(&w->fx, f->pos, shapes_foe_color(FOE_MINE), tune.mine_size * 2.0f, 36);
    const float d = vec3_length(vec3_sub(w->fighter.pos, f->pos));
    if (w->fighter.alive && d < tune.mine_blast) world_hurt_fighter(w, tune.mine_damage * (1.0f - d / tune.mine_blast), FOE_MINE);
    shake_add(&w->shake, tune.trauma_mine, 1.0f);
    f->active = false;
}

static void mine_update(World *w, Foe *f, float dt)
{
    f->vel = vec3_scale(f->vel, SDL_max(0.0f, 1.0f - 0.05f * dt));
    if (station_ring_distance(f->pos) < tune.mine_size * 3.0f) f->vel = vec3_scale(f->vel, -1.0f);   /* it never sticks to the ring */
    const float d = vec3_length(vec3_sub(w->fighter.pos, f->pos));
    if (f->armed < 0.0f && w->fighter.alive && d < tune.mine_trigger) f->armed = 0.0f;
    if (f->armed < 0.0f) return;
    f->armed += dt;
    if (f->armed >= tune.mine_fuse) mine_blow(w, f);
}

/* A raider or bomber that flies into the fighter: both are hurt, the foe is gone. */
static void ram(World *w, Foe *f)
{
    const Fighter *p = &w->fighter;
    if (!p->alive || f->kind == FOE_MINE) return;
    const float reach = foes_radius(f->kind) + ship_def(w->ship)->radius;
    if (vec3_length(vec3_sub(p->pos, f->pos)) > reach) return;
    world_hurt_fighter(w, tune.ram_damage, (int)f->kind);
    particles3_explosion(&w->fx, f->pos, shapes_foe_color(f->kind), tune.raider_size, 24);
    f->active = false;
}

void foes_update(World *w, float dt)
{
    for (int i = 0; i < FOE_MAX; i++) {
        Foe *f = &w->foes[i];
        if (!f->active) continue;
        f->prev_pos = f->pos;
        f->prev_heading = f->heading;
        f->prev_bank = f->bank;
        f->age += dt;
        if (f->flash > 0.0f) f->flash -= dt;
        if (f->fire_cooldown > 0.0f) f->fire_cooldown -= dt;
        switch (f->kind) {
        case FOE_RAIDER: raider_update(w, f, dt); break;
        case FOE_BOMBER: bomber_update(w, f, dt); break;
        case FOE_MINE:   mine_update(w, f, dt); break;
        case FOE_KIND_COUNT:
        default: break;
        }
        if (!f->active) continue;
        f->pos = vec3_add(f->pos, vec3_scale(f->vel, dt));
        ram(w, f);
    }
}

static int foe_points(FoeKind kind)
{
    switch (kind) {
    case FOE_BOMBER: return tune.score_bomber;
    case FOE_MINE:   return tune.score_mine;
    case FOE_RAIDER:
    case FOE_KIND_COUNT:
    default:         return tune.score_raider;
    }
}

bool foes_hit(World *w, int i, int damage, Vec3 at)
{
    if (i < 0 || i >= FOE_MAX || !w->foes[i].active) return false;
    Foe *f = &w->foes[i];
    f->hp -= damage;
    f->flash = 0.1f;
    if (f->hp > 0) return false;
    if (f->kind == FOE_MINE) {
        mine_blow(w, f);   /* shot or not, a mine goes off */
    } else {
        particles3_explosion(&w->fx, f->pos, shapes_foe_color(f->kind), tune.raider_size * (f->kind == FOE_BOMBER ? 1.6f : 1.0f), 40);
        shake_add(&w->shake, tune.trauma_kill, 1.0f);
    }
    f->active = false;
    world_combo_hit(w, at);
    world_emit(w, EVT_FOE_DOWN, (int)f->kind, at);
    world_add_score(w, foe_points(f->kind) * w->combo.level, at);
    if (f->kind != FOE_MINE && rng_float01(&w->rng) < tune.crate_chance) {
        loot_drop_crate(w, f->pos, vec3_scale(f->vel, 0.2f));
    }
    return true;
}

void foes_candidates(const World *w, Aim3Candidate out[FOE_MAX])
{
    for (int i = 0; i < FOE_MAX; i++) {
        const Foe *f = &w->foes[i];
        out[i] = (Aim3Candidate){ f->pos, f->vel, f->active };
    }
}
