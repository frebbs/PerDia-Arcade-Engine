/* =============================================================================
 * game/dev.c: the game's own Debug-build scene variables (the engine's
 * GAME_DEV_SCENE hook, named in game/game_info.h)
 *
 *   PERDIA_ORBIT_VIEW=dock   the fighter starts in the dock, nose down its
 *                          length: the clipped walls from inside
 *   PERDIA_ORBIT_VIEW=ring   the fighter starts close over the ring, by a
 *                          patch of swarm, looking along it
 *   PERDIA_ORBIT_VIEW=roll   the fighter starts rolled a quarter turn
 *   PERDIA_ORBIT_VIEW=dive   the fighter starts high over the hub, nose
 *                          down and moving, with three cells: it coasts
 *                          down through the dock (footage of the dock)
 *   PERDIA_ORBIT_VIEW=fight  a close fight by the ring: raiders, a bomber and
 *                          mines just ahead, swarm on the hull, every
 *                          weapon loaded (footage; the run never counts)
 *   PERDIA_SWARM=N           the swarm grows N steps at once from a few seeds
 *   PERDIA_ARMS=1            every weapon full, at its top level
 *   PERDIA_COCKPIT=1         the cockpit view, whatever the setting says
 * Each but the views marks the run cheated (it never counts).
 * ============================================================================= */

#include "game/world.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/flight.h"
#include "game/foes.h"
#include "game/station.h"

static void place(World *w, Vec3 pos, Quat q)
{
    Fighter *f = &w->fighter;
    f->pos = f->prev_pos = pos;
    f->q = f->prev_q = q;
    f->vel = vec3(0.0f, 0.0f, 0.0f);
    /* In the cockpit the scene's camera sits at the fighter's own place. */
    chase3_place(&w->cam, q, pos, w->cockpit ? (Chase3Offset){ 0.0f, 0.0f, 0.0f } : flight_camera_offset(w));
}

static void grow_swarm(World *w, int steps)
{
    for (int k = 0; k < 6; k++) spread_take(&w->station.swarm, (k * 11) % HULL_U, (k * 5) % HULL_V);
    for (int k = 0; k < steps; k++) spread_step(&w->station.swarm, &w->rng, 0.7f);
    w->cheated = true;
}

/* Foes placed close round the fighter's way in to the ring. */
static void fight_scene(World *w)
{
    grow_swarm(w, 8);
    place(w, vec3(-300.0f, 260.0f, -1500.0f), quat_from_yaw_pitch_roll(0.15f, 0.08f, 0.0f));
    static const FoeKind KINDS[] = { FOE_RAIDER, FOE_RAIDER, FOE_RAIDER, FOE_RAIDER, FOE_BOMBER, FOE_BOMBER, FOE_MINE, FOE_MINE };
    for (size_t k = 0; k < SDL_arraysize(KINDS); k++) {
        if (!foes_spawn(w, KINDS[k])) break;
        Foe *f = &w->foes[k];
        const float a = (float)k * 0.8f;
        f->pos = f->prev_pos = vec3(-300.0f + 420.0f * SDL_sinf(a), 200.0f + 90.0f * SDL_cosf(a * 1.7f), -1000.0f + 160.0f * (float)k);
        f->heading = f->prev_heading = vec3(0.0f, 0.0f, -1.0f);
    }
    for (int k = 1; k < WEAPON_COUNT; k++) w->rack.ammo[k] = w->rack.capacity[k];
    w->cheated = true;
}

void orbit_dev_scene(World *w, int stage)
{
    if (stage != 1) return;
    if (SDL_getenv("PERDIA_COCKPIT") != NULL) w->cockpit = true;
    const char *swarm = SDL_getenv("PERDIA_SWARM");   /* borrowed: owned by the environment */
    if (swarm != NULL) grow_swarm(w, SDL_clamp(SDL_atoi(swarm), 0, 200));
    if (SDL_getenv("PERDIA_ARMS") != NULL) {
        for (int k = 1; k < WEAPON_COUNT; k++) {
            w->rack.ammo[k] = w->rack.capacity[k];
            w->rack.level[k] = w->rack.max_level;
        }
        w->cheated = true;
    }
    const char *view = SDL_getenv("PERDIA_ORBIT_VIEW");
    if (view == NULL) return;
    if (SDL_strcmp(view, "dock") == 0) {
        place(w, vec3(0.0f, tune.hub_height * 0.6f, 0.0f), quat_from_yaw_pitch_roll(0.0f, SDL_PI_F * 0.5f, 0.0f));   /* nose straight down */
    } else if (SDL_strcmp(view, "ring") == 0) {
        grow_swarm(w, 12);
        const Vec3 over = station_hull_point(w->station.spin, 2.0f, 3.0f, 70.0f);
        place(w, over, quat_from_yaw_pitch_roll(0.0f, 0.15f, 0.0f));
    } else if (SDL_strcmp(view, "fight") == 0) {
        fight_scene(w);
    } else if (SDL_strcmp(view, "dive") == 0) {
        place(w, vec3(0.0f, tune.hub_height + 700.0f, -40.0f), quat_from_yaw_pitch_roll(0.0f, SDL_PI_F * 0.47f, 0.3f));
        w->fighter.vel = vec3(0.0f, -300.0f, 12.0f);
        for (int k = 0; k < 3; k++) inventory_add(&w->cargo, PICKUP_CELL);
        if (w->station.swarm.count == 0) grow_swarm(w, 10);
    } else if (SDL_strcmp(view, "roll") == 0) {
        place(w, w->fighter.pos, quat_from_yaw_pitch_roll(0.0f, 0.0f, SDL_PI_F * 0.5f));
    }
}
