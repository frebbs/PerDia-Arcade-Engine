/* =============================================================================
 * game/world_enemies.c: the arena's enemies and pickups (see world.h)
 *
 * WALKERS come over the land from just outside the view on either side and
 * jump what blocks them (walls, and pools: not always far enough); FLYERS
 * come through the air, bobbing, from the wave tune.flyer_first_wave on. Both head for the figure; touching him costs a life. One shot
 * destroys one, and now and then it leaves a PICKUP behind.
 * ============================================================================= */

#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

/* Effect colours (art direction: colours stay in code). */
static const Color ENEMY_SPARK[ENEMY_KIND_COUNT] = { { 1.0f, 0.3f, 0.85f, 1.0f }, { 1.0f, 0.6f, 0.2f, 1.0f } };
static const Color PICKUP_SPARK = { 1.0f, 0.85f, 0.3f, 1.0f };

int world_wave_enemies(int wave)
{
    int count = tune.enemy_count_base + (SDL_max(wave, 1) - 1) * tune.enemy_count_per_wave;
    return SDL_clamp(count, 1, tune.enemy_count_max);
}

int world_enemies_alive(const World *w)
{
    int n = 0;
    for (int i = 0; i < ENEMY_MAX; i++) n += w->enemies[i].active;
    return n;
}

/* How far an enemy's feet are below its middle (a flyer has none: unused). */
static float enemy_feet(EnemyKind kind)
{
    return kind == ENEMY_WALKER ? tune.walker_size * 0.5f : tune.flyer_size * 0.5f;
}

/* Later waves and harder levels are faster (core/difficulty.h's curve). */
static float enemy_speed(const World *w, EnemyKind kind)
{
    const float base = kind == ENEMY_WALKER ? tune.walker_speed : tune.flyer_speed;
    return base * (1.0f + tune.enemy_speed_gain * wave_pressure(w->wave, w->difficulty));
}

void enemies_start_wave(World *w)
{
    w->enemies_to_spawn = world_wave_enemies(w->wave);
    w->spawn_timer = 0.0f;
}

bool world_spawn_enemy(World *w, EnemyKind kind, Vec2 pos)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (e->active) continue;
        /* A compound literal assigns the WHOLE struct: nothing of the enemy
         * that used this slot before is left over. */
        *e = (Enemy){ .active = true, .kind = kind, .phase = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F) };
        e->body.pos = e->body.prev_pos = pos;
        return true;
    }
    return false;
}

/* One enemy of this wave arrives just outside the view, to the left or the
 * right (always the right near the start of the world, where there is no
 * left): a walker on the land there, a flyer high in the air. */
static void arrive(World *w)
{
    const bool flyer = w->wave >= tune.flyer_first_wave && rng_float01(&w->rng) < tune.flyer_share;
    bool left = rng_range(&w->rng, 0, 2) == 0;
    Vec2 view_min, view_max;
    camera_view(&w->camera, &view_min, &view_max);
    if (view_min.x - tune.enemy_spawn_margin < tune.player_edge_margin) left = false;
    float x = left ? view_min.x - tune.enemy_spawn_margin : view_max.x + tune.enemy_spawn_margin;
    /* A walker needs land under it: step further out until there is some. */
    for (int tries = 0; !flyer && tries < 40 && ground_kind_at(&w->ground, x) == GROUND_WATER; tries++) {
        x += (left ? -1.0f : 1.0f) * w->ground.spacing;
    }
    if (flyer) {
        world_spawn_enemy(w, ENEMY_FLYER, vec2(x, rng_float_range(&w->rng, tune.hud_strip_height + 80.0f, (float)GAME_HEIGHT * 0.4f)));
    } else {
        world_spawn_enemy(w, ENEMY_WALKER, vec2(x, ground_y_at(&w->ground, x) - enemy_feet(ENEMY_WALKER)));
    }
}

/* A walker heads for the figure over the land. If a wall stopped it last
 * tick (it wanted to move and didn't), it jumps. */
static void update_walker(World *w, Enemy *e, float dt)
{
    const float dx = w->player.body.pos.x - e->body.pos.x;
    const float way = dx > 4.0f ? 1.0f : dx < -4.0f ? -1.0f : 0.0f;
    const bool blocked = way != 0.0f && e->body.vel.x != 0.0f && e->body.pos.x == e->body.prev_pos.x;
    /* It also jumps when the land ends in water a step ahead. */
    const bool pool = way != 0.0f && ground_kind_at(&w->ground, e->body.pos.x + way * w->ground.spacing * 1.5f) == GROUND_WATER;
    if ((blocked || pool) && e->body.on_ground) e->body.vel.y = -tune.walker_jump_speed;
    e->body.vel.x = way * enemy_speed(w, ENEMY_WALKER);
    GroundBodyMove move = world_body_move(enemy_feet(ENEMY_WALKER));
    ground_body_step(&e->body, &w->ground, &move, dt);
    blocks_collide(&w->objects, &e->body, tune.walker_size * 0.4f, enemy_feet(ENEMY_WALKER), enemy_feet(ENEMY_WALKER));   /* a crate is a wall to it too: it jumps */
}

/* A flyer heads straight for the figure, bobbing up and down as it comes,
 * and never dips into the land. */
static void update_flyer(World *w, Enemy *e, float dt)
{
    e->body.prev_pos = e->body.pos;
    Vec2 to = vec2_sub(w->player.body.pos, e->body.pos);
    const float dist = vec2_length(to);
    if (dist > 1.0f) e->body.pos = vec2_add(e->body.pos, vec2_scale(to, enemy_speed(w, ENEMY_FLYER) * dt / dist));
    e->body.pos.y += SDL_sinf(w->time * tune.flyer_bob_speed + e->phase) * tune.flyer_bob * dt;
    /* Its floor: the land, or the water's surface over a pool (not the pool's bed). */
    const float floor = SDL_min(ground_y_at(&w->ground, e->body.pos.x), w->ground.water_y);
    e->body.pos.y = SDL_min(e->body.pos.y, floor - enemy_feet(ENEMY_FLYER));
}

void enemies_update(World *w, float dt)
{
    w->spawn_timer -= dt;
    if (w->enemies_to_spawn > 0 && w->spawn_timer <= 0.0f) {
        arrive(w);
        w->enemies_to_spawn--;
        w->spawn_timer = tune.enemy_spawn_gap;
    }
    const Player *p = &w->player;
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        if (e->kind == ENEMY_WALKER) update_walker(w, e, dt);
        else update_flyer(w, e, dt);
        if (e->kind == ENEMY_WALKER && e->body.in_water) {   /* it fell in: gone, with a splash, and no points */
            e->active = false;
            particles_sparks(&w->particles, vec2(e->body.pos.x, w->ground.water_y), ENEMY_SPARK[ENEMY_WALKER], 8, -1.0f);
            continue;
        }
        /* Touching the figure: the enemy goes, and so does a life (unless he is invulnerable). */
        const float reach = tune.player_hit_radius * ship_def(w->ship)->hit_radius;
        if (p->alive && p->invuln <= 0.0f && !w->cheat_immortal && vec2_length(vec2_sub(e->body.pos, p->body.pos)) <= reach) {
            enemy_destroy(w, i, false);
            world_kill_player(w, false);
        }
    }
}

int enemy_on_path(const World *w, Vec2 a, Vec2 b)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (e->active && segment_point_distance(a, b, e->body.pos) <= tune.enemy_hit_radius) return i;
    }
    return -1;
}

void enemy_destroy(World *w, int index, bool by_shot)
{
    Enemy *e = &w->enemies[index];
    if (!e->active) return;
    e->active = false;
    const Vec2 at = e->body.pos;
    particles_explosion(&w->particles, at, ENEMY_SPARK[e->kind]);
    shake_add(&w->shake, tune.trauma_enemy, 1.0f);
    if (!by_shot) return;
    world_combo_hit(w, at.x);
    world_emit(w, EVT_ENEMY_SHOT, (int)e->kind, at.x);
    world_add_score(w, (e->kind == ENEMY_FLYER ? tune.score_flyer : tune.score_walker) * w->combo.level, at.x);
    if (rng_float01(&w->rng) < tune.pickup_chance) {
        world_drop_pickup(w, (PickupKind)rng_range(&w->rng, 0, PICKUP_KIND_COUNT), at);
    }
}

void enemies_clear(World *w, bool with_effects)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (!w->enemies[i].active) continue;
        if (with_effects) enemy_destroy(w, i, false);
        else w->enemies[i].active = false;
    }
}

/* ---- Pickups ---------------------------------------------------------------- */

bool world_drop_pickup(World *w, PickupKind kind, Vec2 pos)
{
    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup *k = &w->pickups[i];
        if (k->active) continue;
        *k = (Pickup){ .active = true, .kind = kind, .life = tune.pickup_life };
        k->body.pos = k->body.prev_pos = pos;
        k->body.vel.y = -tune.pickup_pop;   /* it pops up out of the enemy, then gravity brings it down */
        world_emit(w, EVT_PICKUP_DROPPED, (int)kind, pos.x);
        return true;
    }
    return false;
}

/* The figure takes pickup 'k': points, or a timed weapon in hand. */
static void take(World *w, Pickup *k)
{
    Player *p = &w->player;
    k->active = false;
    particles_sparks(&w->particles, k->body.pos, PICKUP_SPARK, 10, 0.0f);
    world_emit(w, EVT_PICKUP_TAKEN, (int)k->kind, k->body.pos.x);
    if (k->kind == PICKUP_POINTS) {
        world_add_score(w, tune.score_pickup, k->body.pos.x);
        return;
    }
    p->weapon = k->kind == PICKUP_SPREAD ? WEAPON_SPREAD : WEAPON_RAPID;
    p->weapon_time = tune.weapon_time;   /* (taking another restarts the clock) */
}

void pickups_update(World *w, float dt)
{
    const Player *p = &w->player;
    GroundBodyMove move = world_body_move(tune.pickup_size * 0.5f);
    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup *k = &w->pickups[i];
        if (!k->active) continue;
        ground_body_step(&k->body, &w->ground, &move, dt);
        k->life -= dt;
        if (k->life <= 0.0f || k->body.in_water) {   /* faded away, or sunk */
            k->active = false;
        } else if (p->alive && vec2_length(vec2_sub(k->body.pos, p->body.pos)) <= tune.pickup_radius) {
            take(w, k);
        }
    }
}
