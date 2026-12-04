/* =============================================================================
 * tests/test_orbit.c: PerDia Orbit's rules, run headless
 *
 * The World needs only an Input struct (filled in by hand) and a fixed dt,
 * so these tests fly whole games in milliseconds: no window, no GPU.
 * 'static World' everywhere: a World is big (the effects pool, the event
 * queue, the hull's grid), so it lives in static memory, not on the stack.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/paths.h"   /* asset_path */
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "game/flight.h"
#include "game/foes.h"
#include "game/loot.h"
#include "game/rocks.h"
#include "game/station.h"
#include "systems/achievements.h"
#include "systems/save.h"   /* GAME_SETTING_*: the game's own settings */
#include "systems/stats.h"

/* A clear Input for this tick, keeping last tick's 'down' as 'was_down'. */
static void clear_input(Input *in)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        in->was_down[a] = in->down[a];
        in->down[a] = false;
    }
    for (int k = 0; k < AXIS_COUNT; k++) in->axis[k] = 0.0f;
    in->mouse_dx = in->mouse_dy = 0.0f;
}

static void finish_input(Input *in)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
    in->move_x = in->axis[AXIS_MOVE_X];
    in->move_y = in->axis[AXIS_MOVE_Y];
}

static void to_playing(World *w, Input *in)
{
    run_ticks(w, in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
}

/* No foes and no rocks: a quiet sky for one rule at a time. */
static void empty_sky(World *w)
{
    for (int i = 0; i < FOE_MAX; i++) w->foes[i].active = false;
    for (int i = 0; i < ROCK_MAX; i++) w->rocks[i].active = false;
    for (int k = 0; k < FOE_KIND_COUNT; k++) w->to_spawn[k] = 0;
    w->to_spawn[FOE_RAIDER] = 1;   /* one still to come, so the wave does not end */
    w->spawn_timer = 1000.0f;
}

static void test_start(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    CHECK(w.fighter.alive && w.fighter.shield == ship_def(SHIP_BALANCED)->shield && rocks_alive(&w) == tune.rock_count);
    CHECK(world_hiscore_counts(&w) && w.rack.selected == WEAPON_PULSE && w.rack.ammo[WEAPON_SEEKER] == tune.craft_seekers[0]);
    CHECK(world_swarm_share(&w) == 0.0f && speech_active(&w.radio));
    Input in;
    memset(&in, 0, sizeof in);
    to_playing(&w, &in);
    CHECK(w.phase == PHASE_PLAYING);
    run_ticks(&w, &in, GAME_TICK_RATE * 3);
    CHECK(world_foes_alive(&w) > 0);
    CHECK(world_wave_foes(1, DIFFICULTY_NORMAL, FOE_BOMBER) == 0 && world_wave_foes(tune.bomber_first_wave, DIFFICULTY_NORMAL, FOE_BOMBER) > 0);
    CHECK(world_wave_foes(9999, DIFFICULTY_INSANE, FOE_RAIDER) <= FOE_MAX / 2);
}

/* The same seed and the same inputs fly the same game. */
static void test_deterministic(void)
{
    static World a, b;
    const GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_HARD, .seed = 4242 };
    world_start(&a, &setup);
    world_start(&b, &setup);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    for (int t = 0; t < GAME_TICK_RATE * 40; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
    }
    CHECK(a.score == b.score && a.wave == b.wave && a.lives == b.lives && a.station.swarm.count == b.station.swarm.count);
    CHECK(a.fighter.pos.x == b.fighter.pos.x && a.fighter.q.w == b.fighter.q.w && a.cam.pos.z == b.cam.pos.z);
}

/* CLASSIC brings the same rocks whatever the seed; ENDLESS follows the seed. */
static void test_modes(void)
{
    static World a, b;
    for (int mode = MODE_CLASSIC; mode <= MODE_ENDLESS; mode++) {
        GameSetup sa = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 1 };
        GameSetup sb = sa;
        sb.seed = 2;
        world_start(&a, &sa);
        world_start(&b, &sb);
        CHECK(a.rocks[0].active && b.rocks[0].active);
        CHECK((a.rocks[0].pos.x == b.rocks[0].pos.x) == (mode == MODE_CLASSIC));
    }
}

/* Mouse motion turns the nose about the fighter's own axes; the roll keys
 * roll it; thrust moves it along its nose; the camera follows. */
static void test_flight(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    empty_sky(&w);
    const Vec3 start = w.fighter.pos;
    /* Thrust: it moves north (its nose), no faster than its top speed. */
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        clear_input(&in);
        in.axis[AXIS_MOVE_Y] = -1.0f;
        in.down[ACTION_THRUST] = true;
        finish_input(&in);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.fighter.pos.z > start.z + 100.0f && SDL_fabsf(w.fighter.pos.x - start.x) < 1.0f);
    CHECK(vec3_length(w.fighter.vel) <= ship_def(w.ship)->top_speed + 0.01f && w.fighter.throttle == 1.0f);
    /* The mouse to the right: the nose turns east (a yaw). */
    clear_input(&in);
    in.mouse_dx = 60.0f;
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    Basis3 b = flight_basis(&w.fighter);
    CHECK(b.forward.x > 0.05f && SDL_fabsf(b.forward.y) < 0.01f);
    /* Rolling right a quarter turn, then the same mouse motion turns it DOWN in the world: its own up is now east. */
    start_game(&w, 3, DIFFICULTY_NORMAL);
    empty_sky(&w);
    const int ticks = (int)(SDL_PI_F * 0.5f / (tune.roll_rate * GAME_TICK_DT) + 0.5f);
    for (int t = 0; t < ticks; t++) {
        clear_input(&in);
        in.axis[AXIS_ROLL] = 1.0f;
        finish_input(&in);
        world_update(&w, &in, GAME_TICK_DT);
    }
    b = flight_basis(&w.fighter);
    CHECK(b.up.x > 0.95f && b.right.y < -0.95f);   /* banked right: the right wing points down */
    clear_input(&in);
    in.mouse_dx = 60.0f;
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    b = flight_basis(&w.fighter);
    CHECK(b.forward.y < -0.05f && SDL_fabsf(b.forward.x) < 0.02f);
    /* INVERT PITCH flips the mouse's up and down. */
    const int values[GAME_SETTING_COUNT + 1] = { 4, 1, 0, 0, 0 };
    orbit_apply_settings(&w, values);
    CHECK(w.invert_pitch && !w.cockpit && w.aim_help && SDL_fabsf(w.mouse_speed - 1.0f) < 0.001f);
    /* The chase camera sits behind and above the fighter. */
    start_game(&w, 3, DIFFICULTY_NORMAL);
    empty_sky(&w);
    memset(&in, 0, sizeof in);   /* (run_ticks leaves the mouse and the axes as they were) */
    run_ticks(&w, &in, 10);
    CHECK(w.cam.pos.z < w.fighter.pos.z - tune.camera_back * 0.9f && w.cam.pos.y > w.fighter.pos.y);
}

/* An analog trigger: half a pull is half the thrust (input_amount). */
static void test_trigger(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 5, DIFFICULTY_NORMAL);
    empty_sky(&w);
    clear_input(&in);
    in.down[ACTION_THRUST] = true;
    in.amount[ACTION_THRUST] = 0.5f;
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(SDL_fabsf(w.fighter.throttle - 0.5f) < 0.001f);
}

/* The ring, the hub, the dock and the hull's cells. */
static void test_station(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    const float R = tune.station_ring, r = tune.station_tube;
    CHECK(SDL_fabsf(station_ring_distance(vec3(R + r + 10.0f, 0.0f, 0.0f)) - 10.0f) < 0.01f);
    CHECK(station_ring_distance(vec3(0.0f, 0.0f, R)) < 0.0f && station_in_dock(vec3(0.0f, 0.0f, 0.0f)) && !station_in_dock(vec3(tune.hub_half, 0.0f, 0.0f)));
    /* A ball pushed into the ring comes out touching it, its inward speed taken away. */
    Vec3 p = vec3(R + r + 2.0f, 0.0f, 0.0f), v = vec3(-50.0f, 0.0f, 0.0f);
    const float into = station_push(&w.station, &p, &v, 8.0f);
    CHECK(into > 49.0f && SDL_fabsf(station_ring_distance(p) - 8.0f) < 0.01f && v.x == 0.0f);
    /* A ball in the dock's middle touches nothing; one against its wall is pushed back in. */
    p = vec3(0.0f, 0.0f, 0.0f);
    v = vec3(0.0f, -100.0f, 0.0f);
    CHECK(station_push(&w.station, &p, &v, 8.0f) == 0.0f && v.y == -100.0f);
    p = vec3(tune.dock_half - 3.0f, 0.0f, 0.0f);
    station_push(&w.station, &p, &v, 8.0f);
    CHECK(p.x <= tune.dock_half - 8.0f + 0.01f);
    /* A segment into the hub's wall hits it; one down the dock does not. */
    Vec3 at;
    bool ring = true;
    CHECK(station_segment_hit(&w.station, vec3(-400.0f, 0.0f, 60.0f), vec3(-tune.hub_half + 5.0f, 0.0f, 60.0f), &at, &ring) && !ring);   /* (z 60: clear of the spoke along the x axis) */
    CHECK(SDL_fabsf(at.x + tune.hub_half) < 0.5f);
    CHECK(!station_segment_hit(&w.station, vec3(0.0f, 400.0f, 0.0f), vec3(0.0f, -400.0f, 0.0f), &at, &ring));
    CHECK(station_segment_hit(&w.station, vec3(R, 200.0f, 1.0f), vec3(R, 0.0f, 1.0f), &at, &ring) && ring);
    /* A cell's middle maps back to the same cell, the ring turned or not. */
    for (int k = 0; k < 2; k++) {
        const float spin = k == 0 ? 0.0f : 1.3f;
        int u = 0, vv = 0;
        station_hull_cell(spin, station_hull_point(spin, 17.0f, 5.0f, 2.0f), &u, &vv);
        CHECK(u == 17 && vv == 5);
        const Vec3 n = station_hull_normal(spin, 17.0f, 5.0f);
        CHECK(SDL_fabsf(vec3_length(n) - 1.0f) < 0.001f);
        CHECK(SDL_fabsf(station_ring_distance(vec3_add(station_hull_point(spin, 17.0f, 5.0f, 0.0f), vec3_scale(n, 30.0f))) - 30.0f) < 0.05f);
    }
}

/* The swarm spreads round the torus; a shot on it clears it; too much loses the game. */
static void test_swarm(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 7, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    empty_sky(&w);
    CHECK(spread_take(&w.station.swarm, HULL_U - 1, HULL_V - 1));
    tune.swarm_chance = 1.0f;
    tune.swarm_step = 0.5f;
    w.station.spread_timer = 0.0f;
    run_ticks(&w, &in, GAME_TICK_RATE * 2);
    CHECK(w.station.swarm.count > 3);
    CHECK(spread_taken(&w.station.swarm, 0, HULL_V - 1) || spread_taken(&w.station.swarm, HULL_U - 1, 0) || w.station.swarm.count > 5);   /* across the seams */
    /* A pulse fired at a swarm cell clears it. */
    tuning_reset(&tune);
    const int before = w.station.swarm.count;
    w.fighter.pos = w.fighter.prev_pos = station_hull_point(w.station.spin, (float)(HULL_U - 1), (float)HULL_V / 4.0f, 120.0f);
    w.fighter.q = quat_identity();
    Vec3 target = station_hull_point(w.station.spin, (float)(HULL_U - 1), (float)HULL_V / 4.0f, 0.0f);
    spread_take(&w.station.swarm, HULL_U - 1, HULL_V / 4);
    w.shots[0] = (Shot){ .active = true, .weapon = WEAPON_PULSE, .damage = 1, .life = 1.0f, .target = -1,
                         .pos = w.fighter.pos, .prev_pos = w.fighter.pos, .vel = vec3_scale(vec3_normalise(vec3_sub(target, w.fighter.pos), vec3(0, -1, 0)), tune.pulse_speed) };
    bool scrubbed = false;
    for (int t = 0; t < 30 && !scrubbed; t++) {
        clear_input(&in);
        finish_input(&in);
        world_update(&w, &in, GAME_TICK_DT);
        scrubbed = saw_event(&w, EVT_HULL_SCRUBBED, -1);
    }
    CHECK(scrubbed && !spread_taken(&w.station.swarm, HULL_U - 1, HULL_V / 4) && w.station.swarm.count < before + 1);
    /* Past the lose share: STATION_LOST, then GAME_OVER. */
    for (int u = 0; u < HULL_U; u++) {
        for (int v = 0; v < HULL_V; v++) spread_take(&w.station.swarm, u, v);
    }
    clear_input(&in);
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_GAME_OVER && saw_event(&w, EVT_STATION_LOST, -1) && saw_event(&w, EVT_GAME_OVER, -1));
}

/* The ring is lost with the fighter still flying: the game is over once,
 * and from then on the player's hands do nothing. Held FIRE and thrust
 * change neither the score nor the lives, the fighter is not lost a second
 * time, and exactly one EVT_GAME_OVER is emitted. */
static void test_over_is_final(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 23, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    empty_sky(&w);
    /* A raider dead ahead: before the fix, a shot fired after game over
     * would score for it. */
    w.fighter.pos = w.fighter.prev_pos = vec3(0.0f, 0.0f, tune.patrol_radius * 0.6f);
    w.fighter.vel = vec3(0.0f, 0.0f, 0.0f);
    CHECK(foes_spawn(&w, FOE_RAIDER));
    const Basis3 b = flight_basis(&w.fighter);
    w.foes[0].pos = w.foes[0].prev_pos = vec3_add(w.fighter.pos, vec3_scale(b.forward, 60.0f));
    w.foes[0].hp = 1;
    for (int u = 0; u < HULL_U; u++) {
        for (int v = 0; v < HULL_V; v++) spread_take(&w.station.swarm, u, v);
    }
    int overs = 0, fired = 0;
    clear_input(&in);
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    overs += saw_event(&w, EVT_GAME_OVER, -1) ? 1 : 0;
    CHECK(w.phase == PHASE_GAME_OVER && w.fighter.alive && overs == 1);
    const int score = w.score, lives = w.lives;
    const Vec3 vel = w.fighter.vel;
    /* Short of the "play again" delay, with FIRE and thrust held all the way. */
    const int ticks = SDL_min(GAME_TICK_RATE, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) - 2);
    CHECK(ticks > 5);
    for (int t = 0; t < ticks; t++) {
        clear_input(&in);
        in.down[ACTION_FIRE] = true;
        in.down[ACTION_THRUST] = true;
        in.axis[AXIS_MOVE_Y] = -1.0f;
        finish_input(&in);
        if (t == 3) {   /* a hit that, in play, would have cost the fighter and a life */
            w.fighter.shield = 0.0f;
            w.fighter.invuln = 0.0f;
            world_hurt_fighter(&w, 100000.0f, FOE_RAIDER);
        }
        world_update(&w, &in, GAME_TICK_DT);
        overs += saw_event(&w, EVT_GAME_OVER, -1) ? 1 : 0;
        fired += saw_event(&w, EVT_SHOT_FIRED, -1) ? 1 : 0;
    }
    CHECK(w.phase == PHASE_GAME_OVER && overs == 1 && fired == 0);
    CHECK(w.score == score && w.lives == lives && w.fighter.alive);
    CHECK(vec3_length(w.fighter.vel) <= vec3_length(vel) + 0.001f);   /* no thrust: it only coasts */
    /* Points offered after the end are refused too (a shot already in flight). */
    world_add_score(&w, 500, w.fighter.pos);
    CHECK(w.score == score);
}

/* A seeker lets go of its foe when the foe is gone, even if a new foe has
 * taken the same pool slot: it must not turn after the newcomer. */
static void test_seeker_target(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 29, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    empty_sky(&w);
    w.fighter.pos = w.fighter.prev_pos = vec3(0.0f, 0.0f, tune.patrol_radius * 0.6f);
    w.fighter.vel = vec3(0.0f, 0.0f, 0.0f);
    CHECK(foes_spawn(&w, FOE_MINE));   /* a mine: it stays where it is put */
    const Uint32 first = w.foes[0].serial;
    const Vec3 start = vec3_add(w.fighter.pos, vec3(0.0f, 300.0f, 0.0f));
    w.foes[0].pos = w.foes[0].prev_pos = vec3_add(start, vec3(0.0f, 0.0f, 400.0f));
    w.foes[0].vel = vec3(0.0f, 0.0f, 0.0f);
    /* A seeker flying along +x, its foe off to the side along +z. */
    w.shots[0] = (Shot){ .active = true, .weapon = WEAPON_SEEKER, .damage = 1, .life = 5.0f, .target = 0, .target_serial = first,
                         .pos = start, .prev_pos = start, .vel = vec3(tune.seeker_speed, 0.0f, 0.0f) };
    run_ticks(&w, &in, 5);
    CHECK(w.shots[0].active && w.shots[0].target == 0 && w.shots[0].vel.z > 0.0f);   /* it turns after its foe */
    /* The foe is gone and another takes its slot, on the other side. */
    w.foes[0].active = false;
    CHECK(foes_spawn(&w, FOE_MINE) && w.foes[0].active && w.foes[0].serial != first && w.foes[0].serial != 0);
    w.foes[0].pos = w.foes[0].prev_pos = vec3_add(w.shots[0].pos, vec3(0.0f, 0.0f, -400.0f));
    w.foes[0].vel = vec3(0.0f, 0.0f, 0.0f);
    const Vec3 vel = w.shots[0].vel;
    run_ticks(&w, &in, 5);
    CHECK(w.shots[0].active && w.shots[0].target == -1);
    CHECK(w.shots[0].vel.x == vel.x && w.shots[0].vel.y == vel.y && w.shots[0].vel.z == vel.z);   /* straight on */
}

/* A bomber that reaches the ring seeds the swarm and is gone. */
static void test_bomber(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 11, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    empty_sky(&w);
    CHECK(foes_spawn(&w, FOE_BOMBER));
    bool seeded = false;
    for (int t = 0; t < GAME_TICK_RATE * 60 && !seeded; t++) {
        w.fighter.invuln = 10.0f;   /* (the fighter just floats) */
        clear_input(&in);
        finish_input(&in);
        world_update(&w, &in, GAME_TICK_DT);
        seeded = saw_event(&w, EVT_HULL_SEEDED, -1);
    }
    CHECK(seeded && w.station.swarm.count > 0 && world_foes_alive_of(&w, FOE_BOMBER) == 0);
}

/* The pulse: a foe dead ahead is shot down, with points and an event. The
 * lock closes on it and solves the lead. */
static void test_shooting(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 13, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    empty_sky(&w);
    w.fighter.pos = w.fighter.prev_pos = vec3(0.0f, 600.0f, -2000.0f);
    CHECK(foes_spawn(&w, FOE_MINE));
    Foe *f = &w.foes[0];
    f->pos = f->prev_pos = vec3(0.0f, 600.0f, -1500.0f);
    f->vel = vec3(0.0f, 0.0f, 0.0f);
    bool locked = false, down = false;
    for (int t = 0; t < GAME_TICK_RATE * 2 && !down; t++) {
        clear_input(&in);
        in.down[ACTION_FIRE] = t > GAME_TICK_RATE;   /* the lock first, then fire */
        finish_input(&in);
        world_update(&w, &in, GAME_TICK_DT);
        locked = locked || saw_event(&w, EVT_TARGET_LOCKED, FOE_MINE);
        down = saw_event(&w, EVT_FOE_DOWN, FOE_MINE);
    }
    CHECK(locked && down && w.score >= tune.score_mine);
}

/* Weapons: the rack's slots, the wheel and the number keys, crates. */
static void test_weapons(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 17, DIFFICULTY_NORMAL);
    empty_sky(&w);
    CHECK(!rack_ready(&w.rack, WEAPON_FAN) && rack_ready(&w.rack, WEAPON_SEEKER));
    clear_input(&in);
    in.down[ACTION_NEXT_WEAPON] = true;   /* a notch of the wheel: the next ready one */
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.rack.selected == WEAPON_SEEKER);
    /* A crate of the fan: its rounds; a full one goes up a level. */
    loot_drop_crate(&w, w.fighter.pos, vec3(0.0f, 0.0f, 0.0f));
    w.pickups[0].weapon = WEAPON_FAN;
    clear_input(&in);
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(saw_event(&w, EVT_CRATE_TAKEN, WEAPON_FAN) && w.rack.ammo[WEAPON_FAN] == tune.crate_rounds[WEAPON_FAN]);
    w.rack.ammo[WEAPON_FAN] = w.rack.capacity[WEAPON_FAN];
    loot_drop_crate(&w, w.fighter.pos, vec3(0.0f, 0.0f, 0.0f));
    w.pickups[0].weapon = WEAPON_FAN;
    clear_input(&in);
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.rack.level[WEAPON_FAN] == 2);
    /* The number key takes the fan; firing it spends rounds and sends several pellets. */
    clear_input(&in);
    in.down[ACTION_WEAPON_2] = true;
    in.down[ACTION_FIRE] = true;
    finish_input(&in);
    world_update(&w, &in, GAME_TICK_DT);
    int pellets = 0;
    for (int i = 0; i < SHOT_MAX; i++) pellets += (w.shots[i].active && w.shots[i].weapon == WEAPON_FAN) ? 1 : 0;
    CHECK(w.rack.selected == WEAPON_FAN && pellets == tune.fan_pellets + 1 && w.rack.ammo[WEAPON_FAN] == w.rack.capacity[WEAPON_FAN] - 1);
    CHECK(saw_event(&w, EVT_SHOT_FIRED, WEAPON_FAN));
}

/* Cells: picked up into the bay, docked through the hub. */
static void test_dock(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 19, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    empty_sky(&w);
    for (int k = 0; k < 3; k++) {
        loot_drop_cell(&w, w.fighter.pos, vec3(0.0f, 0.0f, 0.0f));
        clear_input(&in);
        finish_input(&in);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(w.cargo.count == 3 && saw_event(&w, EVT_CELL_TAKEN, 3));
    for (int u = 0; u < 10; u++) spread_take(&w.station.swarm, u, 0);
    const int before = w.station.swarm.count;
    w.fighter.shield = 1.0f;
    /* Into the dock from above, nose down. */
    w.fighter.pos = w.fighter.prev_pos = vec3(0.0f, tune.hub_height + 30.0f, 0.0f);
    w.fighter.q = quat_from_yaw_pitch_roll(0.0f, SDL_PI_F * 0.5f, 0.0f);
    w.fighter.vel = vec3(0.0f, -150.0f, 0.0f);
    bool docked = false;
    for (int t = 0; t < GAME_TICK_RATE * 2 && !docked; t++) {
        clear_input(&in);
        finish_input(&in);
        world_update(&w, &in, GAME_TICK_DT);
        docked = saw_event(&w, EVT_CELLS_DOCKED, 3);
    }
    CHECK(docked && w.cargo.count == 0 && w.station.swarm.count < before && w.fighter.shield == ship_def(w.ship)->shield);
}

/* The shield takes hits; with none left a hit is a life. Rocks knock the fighter about. */
static void test_shield_and_rocks(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 23, DIFFICULTY_NORMAL);
    empty_sky(&w);
    world_hurt_fighter(&w, 30.0f, FOE_RAIDER);
    CHECK(w.fighter.alive && w.fighter.shield == ship_def(w.ship)->shield - 30.0f && saw_event(&w, EVT_SHIELD_HIT, -1));
    w.fighter.shield = 0.0f;
    world_hurt_fighter(&w, 1.0f, FOE_RAIDER);
    CHECK(!w.fighter.alive && w.lives == NORMAL_LIVES - 1 && saw_event(&w, EVT_PLAYER_HIT, FOE_RAIDER));
    run_ticks(&w, &in, (int)(tune.fighter_dead_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.fighter.alive && w.fighter.invuln > 0.0f);
    /* A big rock shot apart leaves two smaller ones. */
    for (int i = 0; i < ROCK_MAX; i++) w.rocks[i].active = false;
    w.rocks[0] = (Rock){ .active = true, .size = 3, .hp = 1, .q = quat_identity(), .spin = quat_identity(), .pos = vec3(0, 900, 0) };
    CHECK(rocks_hit(&w, 0, 1, w.rocks[0].pos) && rocks_alive(&w) == 2 && saw_event(&w, EVT_ROCK_BROKEN, 3));
    /* A rock that drifts into the fighter pushes it away. */
    w.fighter.invuln = 0.0f;
    for (int i = 0; i < ROCK_MAX; i++) w.rocks[i].active = false;
    w.rocks[0] = (Rock){ .active = true, .size = 2, .hp = 4, .q = quat_identity(), .spin = quat_identity(),
                         .pos = vec3_add(w.fighter.pos, vec3(0.0f, 0.0f, rocks_radius(2) + 5.0f)), .vel = vec3(0.0f, 0.0f, -200.0f) };
    run_ticks(&w, &in, 10);
    CHECK(w.fighter.vel.z < -50.0f && w.fighter.shield < ship_def(w.ship)->shield);
}

/* The demo bot plays a whole game with the shipped achievements and the
 * stats listening on a real bus: it fights, the starters unlock, the stats
 * agree, and nothing overflows (the event queue). */
static void test_bot_session(void)
{
    char path[1024];
    static Achievements a;   /* static: keep it off the stack */
    if (!asset_path(path, sizeof path, "data/achievements.txt") || !achievements_load_defs(&a, path)) {
        CHECK(false);
        return;
    }
    Stats stats;
    stats_init(&stats);
    EventBus bus;
    event_bus_init(&bus);
    event_bus_subscribe(&bus, achievements_listener, &a);
    event_bus_subscribe(&bus, stats_listener, &stats);
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    const GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 99 };
    world_start(&w, &setup);
    event_bus_dispatch(&bus, &w.events);
    int kills = 0, shots = 0, dropped = 0;
    for (int t = 0; t < GAME_TICK_RATE * 120; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        event_bus_dispatch(&bus, &w.events);
        for (int i = 0; i < w.events.count; i++) {
            kills += w.events.items[i].type == EVT_FOE_DOWN ? 1 : 0;
            shots += w.events.items[i].type == EVT_SHOT_FIRED ? 1 : 0;
        }
        dropped += w.events.dropped;
        while (achievements_pop_unlocked(&a) >= 0) {}
    }
    SDL_Log("bot session: wave %d, score %d, kills %d, shots %d, swarm %d%%, lives %d", w.wave, w.score, kills, shots,
            (int)(world_swarm_share(&w) * 100.0f), w.lives);
    CHECK(shots > 30 && kills >= 3 && w.score > 0 && dropped == 0);
    CHECK(stats.value[STAT_FOES] == kills && stats.value[STAT_GAMES] >= 1);
    const int first = achievements_find(&a, "first_sortie"), kill = achievements_find(&a, "first_kill");
    CHECK(first >= 0 && a.unlocked[first] && kill >= 0 && a.unlocked[kill]);
}

int main(void)
{
    tuning_reset(&tune);
    test_start();
    test_deterministic();
    test_modes();
    test_flight();
    test_trigger();
    test_station();
    test_swarm();
    test_over_is_final();
    test_seeker_target();
    test_bomber();
    test_shooting();
    test_weapons();
    test_dock();
    test_shield_and_rocks();
    test_bot_session();
    return test_finish();
}
