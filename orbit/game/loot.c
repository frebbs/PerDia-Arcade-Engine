/* =============================================================================
 * game/loot.c: cells, crates and the dock (see loot.h)
 * ============================================================================= */

#include "game/loot.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/tuning.h"

static const Color CELL_GLOW = { 0.4f, 1.0f, 0.8f, 1.0f };

static void drop(World *w, PickupKind kind, WeaponId weapon, Vec3 at, Vec3 vel)
{
    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup *p = &w->pickups[i];
        if (p->active) continue;
        *p = (Pickup){ .active = true, .kind = kind, .weapon = weapon, .pos = at, .prev_pos = at, .vel = vel, .life = tune.pickup_life };
        return;
    }
}

void loot_drop_cell(World *w, Vec3 at, Vec3 vel)
{
    drop(w, PICKUP_CELL, WEAPON_PULSE, at, vel);
}

void loot_drop_crate(World *w, Vec3 at, Vec3 vel)
{
    /* One of the three weapons that run out (never the pulse). */
    drop(w, PICKUP_CRATE, (WeaponId)rng_range(&w->rng, WEAPON_FAN, WEAPON_COUNT), at, vel);
}

int loot_count(const World *w, PickupKind kind)
{
    int n = 0;
    for (int i = 0; i < PICKUP_MAX; i++) n += (w->pickups[i].active && w->pickups[i].kind == kind) ? 1 : 0;
    return n;
}

/* Flown into: a cell into the bay (if there is room), a crate into the rack. */
static bool collect(World *w, Pickup *p)
{
    if (p->kind == PICKUP_CELL) {
        if (w->cargo.count >= tune.cargo_max || !inventory_add(&w->cargo, PICKUP_CELL)) return false;   /* the bay is full: it stays out there */
        world_emit(w, EVT_CELL_TAKEN, w->cargo.count, p->pos);
        if (w->cargo.count == 1) speech_say(&w->radio, "SPINDLE: CELL ON BOARD. BRING IT TO THE DOCK", tune.radio_time);
        return true;
    }
    const int took = rack_add(&w->rack, (int)p->weapon, tune.crate_rounds[p->weapon]);
    if (took == 0) rack_upgrade(&w->rack, (int)p->weapon);   /* full already: a level up instead */
    world_emit(w, EVT_CRATE_TAKEN, (int)p->weapon, p->pos);
    return true;
}

/* A taken cell of the swarm, looked for from a random start; false if none. */
static bool some_swarm_cell(World *w, int *u, int *v)
{
    const int start = rng_range(&w->rng, 0, HULL_U * HULL_V);
    for (int k = 0; k < HULL_U * HULL_V; k++) {
        const int c = (start + k) % (HULL_U * HULL_V);
        if (spread_taken(&w->station.swarm, c % HULL_U, c / HULL_U)) {
            *u = c % HULL_U;
            *v = c / HULL_U;
            return true;
        }
    }
    return false;
}

/* Through the dock with cells: each scrubs a patch of the swarm. */
static void dock(World *w)
{
    const int n = w->cargo.count;
    if (n <= 0 || !w->fighter.in_dock) return;
    inventory_clear(&w->cargo);
    int cleared = 0;
    for (int k = 0; k < n; k++) {
        int u = 0, v = 0;
        if (some_swarm_cell(w, &u, &v)) cleared += spread_clear_area(&w->station.swarm, u, v, tune.cell_scrub);
    }
    w->fighter.shield = ship_def(w->ship)->shield;
    particles3_motes(&w->fx, w->fighter.pos, CELL_GLOW, 6.0f, 12 * n);
    world_emit(w, EVT_CELLS_DOCKED, n, w->fighter.pos);
    if (cleared > 0) world_emit(w, EVT_HULL_SCRUBBED, cleared, w->fighter.pos);
    world_add_score(w, tune.score_cell * n * n, w->fighter.pos);   /* more at once is worth more */
    char line[SPEECH_TEXT_MAX];
    snprintf(line, sizeof line, "SPINDLE: %d CELL%s IN. SCRUBBING THE HULL", n, n == 1 ? "" : "S");
    speech_say(&w->radio, line, tune.radio_time);
}

void loot_update(World *w, float dt)
{
    const Fighter *f = &w->fighter;
    for (int i = 0; i < PICKUP_MAX; i++) {
        Pickup *p = &w->pickups[i];
        if (!p->active) continue;
        p->prev_pos = p->pos;
        p->vel = vec3_scale(p->vel, SDL_max(0.0f, 1.0f - 0.4f * dt));
        p->pos = vec3_add(p->pos, vec3_scale(p->vel, dt));
        p->spin += dt * 1.6f;
        p->life -= dt;
        if (p->life <= 0.0f) {
            p->active = false;
            continue;
        }
        if (!f->alive) continue;
        /* Drawn in when the fighter is near, then taken on touching. */
        const Vec3 to = vec3_sub(f->pos, p->pos);
        const float d = vec3_length(to);
        if (d < tune.pickup_pull && d > 0.001f) p->vel = vec3_add(p->vel, vec3_scale(to, tune.pickup_pull_speed * dt / d));
        if (d < tune.pickup_reach + ship_def(w->ship)->radius && collect(w, p)) p->active = false;
    }
    dock(w);
}
