/* =============================================================================
 * game/demo_bot.c: the scripted pilot (see demo_bot.h)
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/flight.h"
#include "game/station.h"

/* What the bot goes for: where, how fast it moves, and whether to shoot it. */
typedef struct BotGoal {
    Vec3 at, vel;
    bool shoot;
    bool through;   /* fly through it, not up to it (the dock) */
} BotGoal;

/* The nearest active foe of 'kind' (or of any kind for FOE_KIND_COUNT), or -1. */
static int nearest_foe(const World *w, int kind)
{
    int best = -1;
    float best_d = 1.0e30f;
    for (int i = 0; i < FOE_MAX; i++) {
        const Foe *f = &w->foes[i];
        if (!f->active || (kind != FOE_KIND_COUNT && (int)f->kind != kind)) continue;
        const float d = vec3_length(vec3_sub(f->pos, w->fighter.pos));
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return best;
}

/* The way into the dock: from above the hub, then down through it. */
static BotGoal dock_goal(const World *w)
{
    const Vec3 p = w->fighter.pos;
    const float above = tune.hub_height + 260.0f;
    const bool lined_up = SDL_fabsf(p.x) < tune.dock_half * 0.6f && SDL_fabsf(p.z) < tune.dock_half * 0.6f && p.y > -tune.hub_height;
    if (lined_up) return (BotGoal){ vec3(0.0f, -above, 0.0f), vec3(0.0f, 0.0f, 0.0f), false, true };
    return (BotGoal){ vec3(0.0f, above, 0.0f), vec3(0.0f, 0.0f, 0.0f), false, false };
}

static BotGoal choose(const World *w)
{
    if (w->cargo.count >= 2 || (w->cargo.count > 0 && world_foes_alive(w) == 0)) return dock_goal(w);
    int i = nearest_foe(w, FOE_BOMBER);
    if (i < 0) i = nearest_foe(w, FOE_KIND_COUNT);
    if (i >= 0) return (BotGoal){ w->foes[i].pos, w->foes[i].vel, true, false };
    for (int k = 0; k < PICKUP_MAX; k++) {   /* nothing to fight: go and get a cell */
        if (w->pickups[k].active) return (BotGoal){ w->pickups[k].pos, w->pickups[k].vel, false, true };
    }
    for (int k = 0; k < ROCK_MAX; k++) {     /* or break a rock for one */
        if (w->rocks[k].active) return (BotGoal){ w->rocks[k].pos, w->rocks[k].vel, true, false };
    }
    return (BotGoal){ vec3(0.0f, 400.0f, -1200.0f), vec3(0.0f, 0.0f, 0.0f), false, false };
}

/* A rock in the way ahead: a point to steer for instead (off to its side), or false. */
static bool dodge_rock(const World *w, const Basis3 *b, Vec3 *aim)
{
    const Fighter *f = &w->fighter;
    const float look = 120.0f + vec3_length(f->vel) * 1.2f;
    for (int i = 0; i < ROCK_MAX; i++) {
        const Rock *r = &w->rocks[i];
        if (!r->active) continue;
        const Vec3 rel = vec3_sub(r->pos, f->pos);
        const float along = vec3_dot(rel, b->forward);
        if (along <= 0.0f || along > look) continue;
        const Vec3 side = vec3_sub(rel, vec3_scale(b->forward, along));
        if (vec3_length(side) > tune.rock_size * (float)r->size + 40.0f) continue;
        const Vec3 away = vec3_normalise(vec3_scale(side, -1.0f), b->up);
        *aim = vec3_add(f->pos, vec3_add(vec3_scale(b->forward, 150.0f), vec3_scale(away, 300.0f)));
        return true;
    }
    return false;
}

/* Presses: 'down' this tick, and new presses against last tick's. */
static void press(Input *in, Action a, bool down)
{
    in->down[a] = down;
}

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        in->was_down[a] = in->down[a];
        in->down[a] = false;
    }
    for (int k = 0; k < AXIS_COUNT; k++) in->axis[k] = 0.0f;
    in->mouse_dx = in->mouse_dy = 0.0f;
    const Fighter *f = &w->fighter;
    if (w->phase == PHASE_GAME_OVER || !f->alive) {
        press(in, ACTION_FIRE, w->phase == PHASE_GAME_OVER && (tick % 30) == 0);
    } else {
        BotGoal g = choose(w);
        const Basis3 b = flight_basis(f);
        const float dist = vec3_length(vec3_sub(g.at, f->pos));
        /* Lead the target by the time a pulse takes to get there. */
        Vec3 aim = vec3_add(g.at, vec3_scale(vec3_sub(g.vel, f->vel), dist / tune.pulse_speed));
        /* About to fly into the ring: up and away instead. */
        if (station_ring_distance(vec3_add(f->pos, vec3_scale(f->vel, 0.8f))) < 90.0f && !g.through) aim = vec3_add(f->pos, vec3(0.0f, 400.0f, 0.0f));
        if (!g.through && dodge_rock(w, &b, &aim)) g.shoot = false;
        const Vec3 l = basis3_to_local(&b, vec3_sub(aim, f->pos));
        const float yaw = SDL_atan2f(l.x, l.z), pitch = SDL_atan2f(-l.y, SDL_sqrtf(l.x * l.x + l.z * l.z));
        in->axis[AXIS_LOOK_X] = clampf(yaw * 3.0f, -1.0f, 1.0f);
        in->axis[AXIS_LOOK_Y] = clampf(pitch * 3.0f * (w->invert_pitch ? -1.0f : 1.0f), -1.0f, 1.0f);
        /* Wings level: roll towards where the world's up is seen from the cockpit. */
        const Vec3 up = basis3_to_local(&b, vec3(0.0f, 1.0f, 0.0f));
        if (!g.through) in->axis[AXIS_ROLL] = clampf(SDL_atan2f(up.x, up.y) * 1.5f, -1.0f, 1.0f);
        const bool facing = l.z > 0.0f && SDL_fabsf(yaw) < 0.5f && SDL_fabsf(pitch) < 0.5f;
        const float hold = g.shoot ? 450.0f : 0.0f;   /* a foe is fought from a distance; a cell is flown into */
        in->axis[AXIS_MOVE_Y] = (dist > hold + 150.0f && facing) ? -1.0f : (dist < hold ? 1.0f : 0.0f);
        press(in, ACTION_THRUST, in->axis[AXIS_MOVE_Y] < 0.0f);
        press(in, ACTION_BOOST, dist > 1800.0f && facing && f->boost > 0.6f);
        press(in, ACTION_FIRE, g.shoot && dist < 1500.0f && SDL_fabsf(yaw) < 0.1f && SDL_fabsf(pitch) < 0.1f);
        /* A seeker for a locked foe when there are any, else the pulse. */
        press(in, ACTION_WEAPON_3, w->lock.locked && rack_ready(&w->rack, WEAPON_SEEKER) && w->rack.selected != WEAPON_SEEKER);
        press(in, ACTION_WEAPON_1, !w->lock.locked && w->rack.selected != WEAPON_PULSE);
    }
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
    in->move_x = in->axis[AXIS_MOVE_X];
    in->move_y = in->axis[AXIS_MOVE_Y];
}
