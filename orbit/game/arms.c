/* =============================================================================
 * game/arms.c: weapons, the lock, shots and bolts (see arms.h)
 * ============================================================================= */

#include "game/arms.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/flight.h"
#include "game/foes.h"
#include "game/rocks.h"
#include "game/shapes.h"
#include "game/station.h"
#include "physics/collide3d.h"

static const char *const NAMES[WEAPON_COUNT] = { "PULSE", "FAN", "SEEKER", "FLAK" };
static const Color SPARK = { 1.0f, 0.9f, 0.6f, 1.0f };
static const Color SWARM_SPARK = { 1.0f, 0.3f, 0.55f, 1.0f };

const char *arms_name(WeaponId weapon)
{
    return (weapon >= 0 && weapon < WEAPON_COUNT) ? NAMES[weapon] : "?";
}

float arms_shot_speed(WeaponId weapon)
{
    switch (weapon) {
    case WEAPON_FAN:    return tune.fan_speed;
    case WEAPON_SEEKER: return tune.seeker_speed;
    case WEAPON_FLAK:   return tune.flak_speed;
    case WEAPON_PULSE:
    case WEAPON_COUNT:
    default:            return tune.pulse_speed;
    }
}

void arms_init(World *w)
{
    Rack *r = &w->rack;
    rack_init(r, WEAPON_COUNT, tune.weapon_levels, WEAPON_PULSE);
    r->unlimited[WEAPON_PULSE] = true;
    for (int k = 0; k < WEAPON_COUNT; k++) r->capacity[k] = tune.weapon_capacity[k];
    rack_add(r, WEAPON_SEEKER, ship_def(w->ship)->seekers);
    aim3_lock_clear(&w->lock);
    w->lock_was_locked = false;
}

static Shot *free_shot(World *w)
{
    for (int i = 0; i < SHOT_MAX; i++) {
        if (!w->shots[i].active) return &w->shots[i];
    }
    return NULL;
}

/* One shot of 'weapon' from 'from' along 'dir' (length 1), carried along by
 * the fighter's own velocity. */
static Shot *launch(World *w, WeaponId weapon, Vec3 from, Vec3 dir, int damage, float life)
{
    Shot *s = free_shot(w);
    if (s == NULL) return NULL;
    *s = (Shot){
        .active = true, .weapon = weapon, .target = -1, .damage = damage, .life = life,
        .pos = from, .prev_pos = from, .vel = vec3_add(w->fighter.vel, vec3_scale(dir, arms_shot_speed(weapon))),
    };
    return s;
}

/* 'dir' turned 'yaw' and 'pitch' radians about the fighter's up and right (a fan). */
static Vec3 fanned(const Basis3 *b, float yaw, float pitch)
{
    const Vec3 d = vec3_add(b->forward, vec3_add(vec3_scale(b->right, SDL_tanf(yaw)), vec3_scale(b->up, SDL_tanf(pitch))));
    return vec3_normalise(d, b->forward);
}

/* Fires the weapon in hand; its cooldown. Returns the weapon fired, or -1. */
static int fire(World *w, const Basis3 *b)
{
    Fighter *f = &w->fighter;
    const WeaponId weapon = (WeaponId)w->rack.selected;
    const int level = w->rack.level[weapon];
    const Vec3 aim = w->aim_help ? aim3_fire_direction(&w->lock, b->forward, tune.aim_assist) : b->forward;
    switch (weapon) {
    case WEAPON_FAN:
        for (int k = 0; k < tune.fan_pellets + level - 1; k++) {
            const float t = (float)k / (float)SDL_max(1, tune.fan_pellets + level - 2) - 0.5f;
            launch(w, WEAPON_FAN, flight_muzzle(w, k % 2), fanned(b, t * tune.fan_spread, 0.0f), 1, tune.fan_life);
        }
        f->fire_cooldown = tune.fan_gap;
        break;
    case WEAPON_SEEKER: {
        Shot *s = launch(w, WEAPON_SEEKER, flight_muzzle(w, f->gun), b->forward, tune.seeker_damage * level, tune.seeker_life);
        if (s != NULL && w->lock.locked) {
            s->target = w->lock.target;
            s->target_serial = w->foes[s->target].serial;
        }
        f->fire_cooldown = tune.seeker_gap;
        break;
    }
    case WEAPON_FLAK: {
        Shot *s = launch(w, WEAPON_FLAK, flight_muzzle(w, f->gun), aim, tune.flak_damage + level - 1, tune.flak_life);
        /* Fused for the locked foe's distance, or the plain fuse. */
        const float dist = w->lock.locked ? vec3_length(vec3_sub(w->lock.at, f->pos)) : tune.flak_range;
        if (s != NULL) s->fuse = dist / tune.flak_speed;
        f->fire_cooldown = tune.flak_gap;
        break;
    }
    case WEAPON_PULSE:
    case WEAPON_COUNT:
    default:
        if (launch(w, WEAPON_PULSE, flight_muzzle(w, f->gun), aim, level, tune.pulse_life) == NULL) return -1;
        f->fire_cooldown = tune.pulse_gap;
        break;
    }
    f->gun = 1 - f->gun;
    if (weapon != WEAPON_PULSE) rack_spend(&w->rack);   /* true when it ran dry: the pulse is in hand again */
    return (int)weapon;
}

static void choose(World *w, const Input *in)
{
    static const Action KEYS[WEAPON_COUNT] = { ACTION_WEAPON_1, ACTION_WEAPON_2, ACTION_WEAPON_3, ACTION_WEAPON_4 };
    for (int k = 0; k < WEAPON_COUNT; k++) {
        if (input_pressed(in, KEYS[k])) rack_select(&w->rack, k);
    }
    if (input_pressed(in, ACTION_NEXT_WEAPON)) rack_cycle(&w->rack, +1);
    if (input_pressed(in, ACTION_PREV_WEAPON)) rack_cycle(&w->rack, -1);
}

void arms_update(World *w, const Input *in, float dt)
{
    Fighter *f = &w->fighter;
    choose(w, in);
    /* The lock: every foe a candidate, the nose the guns' direction. */
    Aim3Candidate targets[FOE_MAX];
    foes_candidates(w, targets);
    const Basis3 b = flight_basis(f);
    const Aim3Shot shot = { arms_shot_speed((WeaponId)w->rack.selected), 0.0f, tune.pulse_life * 2.0f };
    const float cone = f->alive ? tune.lock_cone : 0.0f;   /* a cone of 0: no target */
    aim3_lock_update(&w->lock, targets, FOE_MAX, f->pos, f->vel, b.forward, cone, tune.lock_range, tune.lock_time, shot, dt);
    if (w->lock.locked && !w->lock_was_locked) world_emit(w, EVT_TARGET_LOCKED, (int)w->foes[w->lock.target].kind, w->lock.at);
    w->lock_was_locked = w->lock.locked;
    if (!f->alive || f->fire_cooldown > 0.0f || !input_down(in, ACTION_FIRE)) return;
    const int fired = fire(w, &b);
    if (fired >= 0) world_emit(w, EVT_SHOT_FIRED, fired, f->pos);
}

/* A flak burst at 'at': every foe and rock within reach is hit. */
static int burst(World *w, Vec3 at, int damage)
{
    particles3_explosion(&w->fx, at, shapes_weapon_color(WEAPON_FLAK), tune.flak_radius * 0.3f, 30);
    int hits = 0;
    for (int i = 0; i < FOE_MAX; i++) {
        if (w->foes[i].active && vec3_length(vec3_sub(w->foes[i].pos, at)) < tune.flak_radius + foes_radius(w->foes[i].kind)) {
            foes_hit(w, i, damage, w->foes[i].pos);
            hits++;
        }
    }
    for (int i = 0; i < ROCK_MAX; i++) {
        if (w->rocks[i].active && vec3_length(vec3_sub(w->rocks[i].pos, at)) < tune.flak_radius + rocks_radius(w->rocks[i].size)) {
            rocks_hit(w, i, damage, w->rocks[i].pos);
            hits++;
        }
    }
    return hits;
}

/* The ring was hit at 'at': the swarm there is cleared. */
static void hit_hull(World *w, Vec3 at)
{
    int u = 0, v = 0;
    station_hull_cell(w->station.spin, at, &u, &v);
    const int cleared = spread_clear_area(&w->station.swarm, u, v, tune.shot_scrub);
    if (cleared <= 0) return;
    particles3_motes(&w->fx, at, SWARM_SPARK, 4.0f, 6);
    world_emit(w, EVT_HULL_SCRUBBED, cleared, at);
    world_add_score(w, tune.score_scrub * cleared, at);
}

/* What the shot's path this tick meets first: a foe (kind 1), a rock (2),
 * the station (3), or nothing (0). '*index' and '*t' say which and where. */
static int first_hit(const World *w, const Shot *s, int *index, float *t)
{
    const Vec3 move = vec3_sub(s->pos, s->prev_pos);
    const Sphere3 ball = { s->prev_pos, tune.shot_radius };
    int what = 0;
    *t = 2.0f;
    Hit3 hit;
    for (int i = 0; i < FOE_MAX; i++) {
        const Foe *f = &w->foes[i];
        if (!f->active || !sweep3_sphere_sphere(ball, move, (Sphere3){ f->pos, foes_radius(f->kind) }, &hit) || hit.t >= *t) continue;
        *t = hit.t;
        *index = i;
        what = 1;
    }
    for (int i = 0; i < ROCK_MAX; i++) {
        const Rock *r = &w->rocks[i];
        if (!r->active || !sweep3_sphere_sphere(ball, move, (Sphere3){ r->pos, rocks_radius(r->size) }, &hit) || hit.t >= *t) continue;
        *t = hit.t;
        *index = i;
        what = 2;
    }
    Vec3 at;
    bool ring = false;
    if (station_segment_hit(&w->station, s->prev_pos, s->pos, &at, &ring)) {
        const float len = SDL_max(vec3_length(move), 0.0001f);
        const float ts = vec3_length(vec3_sub(at, s->prev_pos)) / len;
        if (ts < *t) {
            *t = ts;
            *index = ring ? 1 : 0;
            what = 3;
        }
    }
    return what;
}

/* A seeker's 'target' is an index into the foe pool, and a pool slot is
 * reused: when the foe dies, the next one to arrive may be given the same
 * slot. The index alone would then point at a stranger, so the seeker also
 * remembers the foe's serial number, and lets go (target -1: it flies
 * straight on) once the slot is empty or holds a different foe. */
static void seeker_check_target(const World *w, Shot *s)
{
    if (s->target < 0) return;
    const Foe *f = &w->foes[s->target];
    if (!f->active || f->serial != s->target_serial) s->target = -1;
}

/* A seeker turns towards its foe, a share of the way each tick. */
static void steer_seeker(const World *w, Shot *s, float dt)
{
    if (s->target < 0 || !w->foes[s->target].active) return;
    s->vel = vec3_steer_keep_speed(s->vel, vec3_sub(w->foes[s->target].pos, s->pos), tune.seeker_turn, dt);   /* render3d/math3d.h */
}

static void shot_update(World *w, Shot *s, float dt)
{
    s->prev_pos = s->pos;
    if (s->weapon == WEAPON_SEEKER) {
        seeker_check_target(w, s);
        steer_seeker(w, s, dt);
        particles3_exhaust(&w->fx, s->pos, vec3_normalise(vec3_scale(s->vel, -1.0f), vec3(0.0f, 0.0f, -1.0f)), 40.0f, shapes_weapon_color(WEAPON_SEEKER), 2.0f, 0.6f);
    }
    s->pos = vec3_add(s->pos, vec3_scale(s->vel, dt));
    s->life -= dt;
    int index = 0;
    float t = 0.0f;
    const int what = first_hit(w, s, &index, &t);
    if (what != 0) {
        const Vec3 at = vec3_lerp(s->prev_pos, s->pos, t);
        s->active = false;
        if (s->weapon == WEAPON_FLAK) burst(w, at, s->damage);
        else if (what == 1) foes_hit(w, index, s->damage, at);
        else if (what == 2) rocks_hit(w, index, s->damage, at);
        else if (index == 1) hit_hull(w, at);
        if (what == 3) particles3_explosion(&w->fx, at, SPARK, 3.0f, 6);
        return;
    }
    if (s->fuse > 0.0f) {
        s->fuse -= dt;
        if (s->fuse <= 0.0f) {
            s->active = false;
            if (burst(w, s->pos, s->damage) == 0) w->wave_misses++;
            return;
        }
    }
    if (s->life > 0.0f) return;
    s->active = false;
    w->wave_misses++;
    world_emit(w, EVT_SHOT_MISSED, (int)s->weapon, s->pos);
}

bool arms_fire_bolt(World *w, Vec3 from, Vec3 vel)
{
    for (int i = 0; i < BOLT_MAX; i++) {
        Bolt *b = &w->bolts[i];
        if (b->active) continue;
        *b = (Bolt){ .active = true, .pos = from, .prev_pos = from, .vel = vel, .life = tune.bolt_life };
        return true;
    }
    return false;
}

static void bolt_update(World *w, Bolt *b, float dt)
{
    b->prev_pos = b->pos;
    b->pos = vec3_add(b->pos, vec3_scale(b->vel, dt));
    b->life -= dt;
    Hit3 hit;
    const Fighter *f = &w->fighter;
    const Sphere3 ball = { b->prev_pos, tune.shot_radius };
    if (f->alive && sweep3_sphere_sphere(ball, vec3_sub(b->pos, b->prev_pos), (Sphere3){ f->pos, ship_def(w->ship)->radius }, &hit)) {
        b->active = false;
        world_hurt_fighter(w, tune.bolt_damage, FOE_RAIDER);
        return;
    }
    Vec3 at;
    bool ring = false;
    if (b->life <= 0.0f || station_segment_hit(&w->station, b->prev_pos, b->pos, &at, &ring)) b->active = false;
}

void arms_shots_update(World *w, float dt)
{
    for (int i = 0; i < SHOT_MAX; i++) {
        if (w->shots[i].active) shot_update(w, &w->shots[i], dt);
    }
    for (int i = 0; i < BOLT_MAX; i++) {
        if (w->bolts[i].active) bolt_update(w, &w->bolts[i], dt);
    }
}
