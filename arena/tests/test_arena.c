/* =============================================================================
 * tests/test_arena.c: the arena game's rules, run headless
 *
 * The World needs only an Input struct (filled in by hand) and a fixed dt,
 * so these tests play in milliseconds: no window, no GPU. 'static World'
 * everywhere: a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 *
 * The arena's land is generated, so most tests first make it FLAT (flat())
 * and then build by hand exactly the hill, wall, pool or bridge they are
 * about: a test should not depend on what the generator happens to make.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/paths.h"
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "game/world_internal.h"   /* world_kill_player: a life lost at a chosen moment */
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "systems/achievements.h"
#include "systems/stats.h"
#include "render/vecfont.h"   /* vecfont_drawable */

/* One tick with the given push on the move keys and FIRE held or not (JUMP not held). */
static void step(World *w, Input *in, float move_x, float move_y, bool fire)
{
    in->down[ACTION_JUMP] = false;
    fake_input(in, fire, move_x);
    in->move_y = move_y;
    world_update(w, in, GAME_TICK_DT);
}

/* One tick with JUMP held (a fresh press if the tick before was a plain step). */
static void step_jump(World *w, Input *in, float move_x)
{
    fake_input(in, false, move_x);  /* (it copies what was down the tick before into was_down) */
    in->down[ACTION_JUMP] = true;
    in->pressed[ACTION_JUMP] = !in->was_down[ACTION_JUMP];   /* a press only if it was not already down */
    in->move_y = 0.0f;
    world_update(w, in, GAME_TICK_DT);
}

/* Makes the whole world flat, bare land: no feature has any weight, no
 * chunk gets a crate or a platform, and the window is generated again from
 * the start. Call straight after starting. It changes two tuned numbers:
 * a test that wants the real ones calls tuning_reset(&tune) first. */
static void flat(World *w)
{
    w->land.flat_weight = w->land.hill_weight = w->land.plateau_weight = w->land.pool_weight = 0.0f;
    ground_init(&w->ground, tune.land_spacing, 0.0f, w->land.base_y, 30.0f);
    land_fill(&w->ground, &w->land, 0);
    tune.crate_chance = tune.platform_chance = 0.0f;
    world_place_objects(w);
}

/* Runs until the figure stands on the land (he starts in the air), and past the intro. */
static void settle(World *w, Input *in)
{
    run_ticks(w, in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    for (int t = 0; t < GAME_TICK_RATE * 3 && !w->player.body.on_ground; t++) run_ticks(w, in, 1);
}

/* No enemies on the field and none to come for a long time (so the wave stays open). */
static void quiet(World *w)
{
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies[i].active = false;
    w->enemies_to_spawn = 1;
    w->spawn_timer = 100000.0f;
}

/* A started game on flat land, the figure standing, no enemies about. */
static void calm_start(World *w, Input *in, Uint64 seed)
{
    memset(in, 0, sizeof *in);
    start_game(w, seed, DIFFICULTY_NORMAL);
    flat(w);
    settle(w, in);
    quiet(w);
}

static float feet_y(const World *w)
{
    return w->player.body.pos.y + world_player_height(w) * 0.5f;
}

static void test_start_and_gravity(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    /* The figure: alive, near the start of the world, in the air, gun to the right. */
    const Player *p = &w.player;   /* borrowed: a look into the World */
    CHECK(p->alive && p->body.pos.x == tune.player_start_x && p->body.pos.y == (float)GAME_HEIGHT * 0.5f && !p->body.on_ground);
    CHECK(p->aim.x == 1.0f && p->aim.y == 0.0f && world_shots_active(&w) == 0 && world_hiscore_counts(&w));
    /* The view starts at the left end of the world, with him in it. */
    Vec2 view_min, view_max;
    camera_view(&w.camera, &view_min, &view_max);
    /* (How wide the view is depends on the zoom: the screen's width / tune.camera_zoom.) */
    CHECK(SDL_fabsf(view_min.x) < 0.01f && SDL_fabsf(view_max.x - (float)GAME_WIDTH / tune.camera_zoom) < 0.01f && w.camera.prev_pos.x == w.camera.pos.x);
    /* Gravity: he drops, straight down, and lands with his feet on the land (flat at the start of any world). */
    run_ticks(&w, &in, 5);
    CHECK(p->body.pos.y > (float)GAME_HEIGHT * 0.5f && p->body.vel.y > 0.0f && p->body.pos.x == tune.player_start_x);
    settle(&w, &in);
    const float base = (float)GAME_HEIGHT - tune.ground_base;
    CHECK(w.phase == PHASE_PLAYING && p->body.on_ground && SDL_fabsf(feet_y(&w) - base) < 0.01f && p->safe_x == tune.player_start_x);
}

static void test_walking_and_jumping(void)
{
    static World w;
    Input in;
    calm_start(&w, &in, 1);
    const Player *p = &w.player;
    /* Walking on the flat: at the walking speed, legs swinging, gun the way he goes. */
    float from = p->body.pos.x;
    for (int t = 0; t < 10; t++) step(&w, &in, 1.0f, 0.0f, false);
    CHECK(SDL_fabsf((p->body.pos.x - from) - tune.player_speed * GAME_TICK_DT * 10.0f) < 0.01f);
    CHECK(p->moving && p->stride > 0.0f && p->aim.x == 1.0f && p->aim.y == 0.0f && p->body.on_ground);
    /* Standing still: he stops, the gun stays. */
    from = p->body.pos.x;
    step(&w, &in, 0.0f, 0.0f, false);
    CHECK(!p->moving && p->body.pos.x == from && p->aim.x == 1.0f);
    /* The gun follows the push, eight ways: down-left, with length 1, without walking down. */
    step(&w, &in, -1.0f, 1.0f, false);
    CHECK(SDL_fabsf(p->aim.x + 0.7071f) < 0.001f && SDL_fabsf(p->aim.y - 0.7071f) < 0.001f && p->body.on_ground);
    /* Pushing UP turns the gun up and does NOT jump. */
    step(&w, &in, 0.0f, 0.0f, false);
    const float ground = p->body.pos.y;
    step(&w, &in, 0.0f, -1.0f, false);
    CHECK(p->body.on_ground && p->body.pos.y == ground && p->aim.x == 0.0f && p->aim.y == -1.0f);
    /* JUMP: up he goes (the gun stays as it was), comes down on the same land; holding it does not bounce him. */
    step_jump(&w, &in, 0.0f);
    CHECK(!p->body.on_ground && p->body.pos.y < ground && p->aim.y == -1.0f);
    float top = p->body.pos.y;
    int landings = 0;
    for (int t = 0; t < GAME_TICK_RATE * 3; t++) {
        const bool was = p->body.on_ground;
        step_jump(&w, &in, 0.0f);                   /* JUMP held the whole time */
        top = SDL_min(top, p->body.pos.y);
        landings += !was && p->body.on_ground;
    }
    CHECK(landings == 1 && p->body.on_ground && SDL_fabsf(p->body.pos.y - ground) < 0.01f);
    CHECK(ground - top > tune.land_plateau_height);  /* high enough for the tallest plateau the world makes */
    /* The left end of the world is a wall. */
    for (int t = 0; t < GAME_TICK_RATE * 3; t++) step(&w, &in, -1.0f, 0.0f, false);
    CHECK(p->body.pos.x == tune.player_edge_margin);

    /* A hill built by hand (gentle sides): walked over, feet on the land all the way. */
    const float base = w.land.base_y;
    ground_raise(&w.ground, 1000.0f, 1300.0f, 95.0f, 180.0f);
    bool on_land = true, climbed = false;
    for (int t = 0; t < GAME_TICK_RATE * 8 && p->body.pos.x < 1700.0f; t++) {
        step(&w, &in, 1.0f, 0.0f, false);
        on_land = on_land && p->body.on_ground && SDL_fabsf(feet_y(&w) - ground_y_at(&w.ground, p->body.pos.x)) < 0.01f;
        climbed = climbed || feet_y(&w) < base - 90.0f;
    }
    CHECK(on_land && climbed && p->body.pos.x >= 1700.0f);
    /* A plateau (steep sides): a wall when walked at, and a jump gets onto it. */
    ground_raise(&w.ground, 2200.0f, 2600.0f, 150.0f, 40.0f);
    for (int t = 0; t < GAME_TICK_RATE * 4; t++) step(&w, &in, 1.0f, 0.0f, false);
    CHECK(p->body.pos.x < 2200.0f && p->body.pos.x > 2000.0f);
    step_jump(&w, &in, 1.0f);
    for (int t = 0; t < 30; t++) step(&w, &in, 1.0f, 0.0f, false);   /* half a second: onto it, not off its far side */
    for (int t = 0; t < 30; t++) step(&w, &in, 0.0f, 0.0f, false);
    CHECK(p->body.pos.x > 2200.0f && p->body.pos.x < 2600.0f && SDL_fabsf(feet_y(&w) - (base - 150.0f)) < 1.0f);
}

/* Pools of water and bridges. */
static void test_water(void)
{
    static World w;
    Input in;
    calm_start(&w, &in, 1);
    const Player *p = &w.player;
    ground_water(&w.ground, 1000.0f, 1200.0f, tune.land_water_depth);
    /* Walking into the pool: a splash, a life lost... */
    bool hit = false;
    for (int t = 0; t < GAME_TICK_RATE * 5 && !hit; t++) {
        step(&w, &in, 1.0f, 0.0f, false);
        hit = saw_event(&w, EVT_PLAYER_HIT, -1);
    }
    CHECK(hit && !p->alive && w.lives == NORMAL_LIVES - 1 && p->body.pos.x > 1000.0f && p->body.pos.x < 1200.0f);
    /* ...and he comes back standing on the bank he left, on land, invulnerable. */
    run_ticks(&w, &in, (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2);
    CHECK(p->alive && p->invuln > 0.0f && p->body.pos.x <= 1000.0f && p->body.pos.x > 900.0f && p->body.on_ground);
    CHECK(ground_kind_at(&w.ground, p->body.pos.x) == GROUND_LAND);
    /* Invulnerability is against enemies, not water: walking in again costs another life. */
    hit = false;
    for (int t = 0; t < GAME_TICK_RATE * 5 && !hit; t++) {
        step(&w, &in, 1.0f, 0.0f, false);
        hit = saw_event(&w, EVT_PLAYER_HIT, -1);
    }
    CHECK(hit && w.lives == NORMAL_LIVES - 2);
    run_ticks(&w, &in, (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2);
    /* A running jump from the bank clears it. */
    while (p->body.pos.x < 985.0f) step(&w, &in, 1.0f, 0.0f, false);
    step_jump(&w, &in, 1.0f);
    for (int t = 0; t < GAME_TICK_RATE; t++) step(&w, &in, 1.0f, 0.0f, false);
    CHECK(p->alive && w.lives == NORMAL_LIVES - 2 && p->body.pos.x > 1200.0f && p->body.on_ground);
    /* With a bridge over it he just walks back across, dry, and the bridge counts as safe ground. */
    ground_bridge(&w.ground, 1000.0f, 1200.0f);
    bool on_deck = false;
    for (int t = 0; t < GAME_TICK_RATE * 3 && p->body.pos.x > 900.0f; t++) {
        step(&w, &in, -1.0f, 0.0f, false);
        on_deck = on_deck || (p->body.pos.x > 1050.0f && p->body.pos.x < 1150.0f && p->body.on_ground && p->safe_x == p->body.pos.x);
    }
    CHECK(p->alive && on_deck && w.lives == NORMAL_LIVES - 2 && p->body.pos.x <= 900.0f);
    /* A walker on the far bank comes for him, jumps at the water's edge, falls short and is gone: no points. */
    ground_water(&w.ground, 1000.0f, 1200.0f, tune.land_water_depth);   /* (the bridge is washed away) */
    w.player.invuln = 0.0f;
    const int score = w.score;
    CHECK(world_spawn_enemy(&w, ENEMY_WALKER, vec2(1500.0f, w.land.base_y - tune.walker_size * 0.5f)));
    for (int t = 0; t < GAME_TICK_RATE * 6 && world_enemies_alive(&w) > 0; t++) step(&w, &in, 0.0f, 0.0f, false);
    CHECK(world_enemies_alive(&w) == 0 && w.score == score && p->alive);
}

/* Runs 'ticks' ticks with no input, counting the events of 'type'. */
static int count_ticks(World *w, Input *in, int ticks, EventType type)
{
    int seen = 0;
    for (int t = 0; t < ticks; t++) {
        run_ticks(w, in, 1);
        seen += saw_event(w, type, -1) ? 1 : 0;
    }
    return seen;
}

/* A life lost while "WAVE CLEAR" or "GET READY" shows is handled like any
 * other: on the last life the game ends there (no next wave is started for
 * a figure that is gone), and with lives left he is back before the wave. */
static void test_death_between_waves(void)
{
    static World w;
    Input in;
    const int dead_ticks = (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2;
    const int clear_ticks = (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2;
    /* The last life, lost during WAVE CLEAR. */
    calm_start(&w, &in, 3);
    world_cheat_clear_wave(&w);
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR && w.wave == 1);
    w.cheated = false;   /* (the cheat only cleared the field for the test) */
    w.lives = 1;
    world_kill_player(&w, true);
    CHECK(!w.player.alive && w.lives == 0);
    int overs = 0, starts = 0;
    for (int t = 0; t < dead_ticks + clear_ticks + GAME_TICK_RATE; t++) {
        run_ticks(&w, &in, 1);
        overs += saw_event(&w, EVT_GAME_OVER, -1) ? 1 : 0;
        starts += saw_event(&w, EVT_WAVE_STARTED, -1) ? 1 : 0;
    }
    CHECK(w.phase == PHASE_GAME_OVER && w.wave == 1 && overs == 1 && starts == 0);
    /* With a life left he comes back, and only then does wave 2 begin. */
    calm_start(&w, &in, 3);
    world_cheat_clear_wave(&w);
    run_ticks(&w, &in, 1);
    w.phase_time = tune.wave_clear_time;   /* the pause is up on the very tick he is lost */
    world_kill_player(&w, true);
    run_ticks(&w, &in, 2);
    CHECK(w.phase == PHASE_WAVE_CLEAR && w.wave == 1 && !w.player.alive);
    CHECK(count_ticks(&w, &in, dead_ticks, EVT_WAVE_STARTED) == 1);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 2 && w.player.alive && w.lives == NORMAL_LIVES - 1);
    /* The last life, lost during GET READY: game over when the explosion is
     * done, not held back until the intro ends. */
    tune.wave_intro_time = tune.player_dead_time + 5.0f;
    memset(&in, 0, sizeof in);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    flat(&w);
    w.lives = 1;
    world_kill_player(&w, true);
    CHECK(count_ticks(&w, &in, dead_ticks, EVT_GAME_OVER) == 1);
    CHECK(w.phase == PHASE_GAME_OVER && w.wave == 1);
    tuning_reset(&tune);
}

/* The camera follows him, the land's window follows the camera, and the world is the same world each time. */
static void test_camera_and_world(void)
{
    static World w;
    Input in;
    calm_start(&w, &in, 1);
    const Player *p = &w.player;
    for (int t = 0; t < GAME_TICK_RATE * 30; t++) {
        step(&w, &in, 1.0f, 0.0f, false);
        Vec2 view_min, view_max;
        camera_view(&w.camera, &view_min, &view_max);
        CHECK(p->body.pos.x > view_min.x + 200.0f && p->body.pos.x < view_max.x - 200.0f);        /* he stays well inside the view */
        CHECK(view_min.x >= 0.0f && ground_min_x(&w.ground) <= view_min.x && ground_max_x(&w.ground) >= view_max.x + 600.0f);   /* and the view inside the land */
    }
    CHECK(p->body.pos.x > 12000.0f && w.camera.pos.x > p->body.pos.x && ground_min_x(&w.ground) > 5000.0f);   /* (the camera looks a little ahead) */
    /* Shots are gone once they leave the VIEW, wherever in the world that is. */
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(world_shots_active(&w) == 1);
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) step(&w, &in, 0.0f, 0.0f, false);
    CHECK(world_shots_active(&w) == 0);
    /* Back to the start: the camera stops at the world's left end. */
    for (int t = 0; t < GAME_TICK_RATE * 40; t++) step(&w, &in, -1.0f, 0.0f, false);
    CHECK(p->body.pos.x == tune.player_edge_margin && SDL_fabsf(w.camera.pos.x - (float)GAME_WIDTH * 0.5f / tune.camera_zoom) < 0.01f && ground_min_x(&w.ground) == 0.0f);

    /* The generated world: CLASSIC is the same land whatever the seed; ENDLESS follows the seed;
     * the same seed is the same land (and the same objects on it); and it does have features. */
    tuning_reset(&tune);
    static World a, b;
    for (int mode = MODE_CLASSIC; mode <= MODE_ENDLESS; mode++) {
        GameSetup sa = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 11 }, sb = sa;
        sb.seed = 12;
        world_start(&a, &sa);
        world_start(&b, &sb);
        CHECK(same_bytes(a.ground.y, b.ground.y, sizeof a.ground.y) == (mode == MODE_CLASSIC));
        world_start(&b, &sa);
        CHECK(same_bytes(a.ground.y, b.ground.y, sizeof a.ground.y) && same_bytes(a.ground.kind, b.ground.kind, sizeof a.ground.kind));
        CHECK(blocks_count(&a.objects) == blocks_count(&b.objects));
        for (int i = 0; i < BLOCK_MAX; i++) CHECK(a.objects.items[i].active == b.objects.items[i].active && a.objects.items[i].pos.x == b.objects.items[i].pos.x);
    }
    bool shaped = false;
    for (int i = 0; i < GROUND_POINTS; i++) shaped = shaped || a.ground.y[i] != a.land.base_y;
    CHECK(shaped);
}

/* Objects made of blocks: crates that stop him until a shot breaks them, platforms to stand on. */
static void test_objects(void)
{
    static World w;
    Input in;
    calm_start(&w, &in, 1);
    const Player *p = &w.player;
    /* A crate on every chunk of (flat) land but the first: chunks 1 to 7 of the window. */
    tune.crate_chance = 1.0f;
    world_place_objects(&w);
    CHECK(blocks_count(&w.objects) == LAND_WINDOW_CHUNKS - 1);
    const Block *crate = NULL;                    /* borrowed: the nearest crate, in chunk 1 */
    for (int i = 0; i < BLOCK_MAX; i++) if (w.objects.items[i].active && w.objects.items[i].tag == 1) crate = &w.objects.items[i];
    CHECK(crate != NULL && crate->kind == OBJECT_CRATE);
    if (crate == NULL) return;
    const float crate_x = crate->pos.x, half = tune.crate_size * 0.5f;
    CHECK(SDL_fabsf(crate->pos.y + half - w.land.base_y) < 0.01f);          /* it stands on the land */
    /* Walking at it: stopped at its side. */
    for (int t = 0; t < GAME_TICK_RATE * 4; t++) step(&w, &in, 1.0f, 0.0f, false);
    CHECK(p->body.pos.x < crate_x - half && p->body.pos.x > crate_x - half - 40.0f && p->body.on_ground);
    /* A jump onto it: he stands on its top. */
    step_jump(&w, &in, 1.0f);
    for (int t = 0; t < 12; t++) step(&w, &in, 1.0f, 0.0f, false);
    for (int t = 0; t < 40; t++) step(&w, &in, 0.0f, 0.0f, false);
    CHECK(p->body.on_ground && SDL_fabsf(feet_y(&w) - (w.land.base_y - tune.crate_size)) < 0.01f && SDL_fabsf(p->body.pos.x - crate_x) < half + 20.0f);
    /* Back down on the left; one shot breaks it: the event, the points, and the way is clear. */
    for (int t = 0; t < 40; t++) step(&w, &in, -1.0f, 0.0f, false);
    step(&w, &in, 1.0f, 0.0f, false);
    tune.crate_pickup_chance = 0.0f;
    bool broke = false;
    for (int t = 0; t < GAME_TICK_RATE && !broke; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        broke = saw_event(&w, EVT_CRATE_BROKEN, -1);
    }
    CHECK(broke && w.score == tune.score_crate && blocks_count(&w.objects) == LAND_WINDOW_CHUNKS - 2 && w.changes.count == 1 && w.wave_misses == 0);
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    for (int t = 0; t < 40; t++) step(&w, &in, 1.0f, 0.0f, false);
    CHECK(p->body.pos.x > crate_x + half);
    /* It stays broken when the objects are put in again (as they are whenever the land's window moves). */
    world_place_objects(&w);
    bool back = false;
    for (int i = 0; i < BLOCK_MAX; i++) back = back || (w.objects.items[i].active && w.objects.items[i].tag == 1);
    CHECK(!back && blocks_count(&w.objects) == LAND_WINDOW_CHUNKS - 2);

    /* Platforms instead: one floats over every chunk; a jump from beside it lands him on it, and it stops shots. */
    tune.crate_chance = 0.0f;
    tune.platform_chance = 1.0f;
    world_place_objects(&w);
    const Block *ledge = NULL;
    for (int i = 0; i < BLOCK_MAX; i++) if (w.objects.items[i].active && w.objects.items[i].tag == 3) ledge = &w.objects.items[i];
    CHECK(ledge != NULL && ledge->kind == OBJECT_PLATFORM);
    if (ledge == NULL) return;
    const float left = ledge->pos.x - ledge->half.x, top = ledge->pos.y - ledge->half.y;
    while (p->body.pos.x < left - 150.0f) step(&w, &in, 1.0f, 0.0f, false);
    step_jump(&w, &in, 1.0f);
    for (int t = 0; t < 24; t++) step(&w, &in, 1.0f, 0.0f, false);
    for (int t = 0; t < 40; t++) step(&w, &in, 0.0f, 0.0f, false);
    CHECK(p->body.on_ground && SDL_fabsf(feet_y(&w) - top) < 0.01f && p->body.pos.x > left - 20.0f);
    for (int t = 0; t < GAME_TICK_RATE; t++) step(&w, &in, 1.0f, 0.0f, false);          /* off its far end: back on the land */
    CHECK(SDL_fabsf(feet_y(&w) - w.land.base_y) < 0.01f);
    while (p->body.pos.x > ledge->pos.x) step(&w, &in, -1.0f, 0.0f, false);             /* under its middle */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    const int misses = w.wave_misses;
    step(&w, &in, 0.0f, -1.0f, false);
    step(&w, &in, 0.0f, 0.0f, true);
    for (int t = 0; t < 10; t++) step(&w, &in, 0.0f, 0.0f, false);
    CHECK(world_shots_active(&w) == 0 && w.wave_misses == misses + 1 && blocks_count(&w.objects) > 0);   /* stopped under it, long before the top of the view */
    tuning_reset(&tune);
}

/* The memory of broken crates (systems/worldchanges.h) holds WORLDCHANGES_MAX
 * of them, by chunk; full, it forgets the one FARTHEST from the crate just
 * broken. Breaking a crate twice takes no more room. */
static void test_broken_crates_are_forgotten_farthest_first(void)
{
    static World w;
    start_game(&w, 3, DIFFICULTY_NORMAL);
    worldchanges_clear(&w.changes);
    for (long chunk = 1; chunk <= WORLDCHANGES_MAX; chunk++) world_crate_broken(&w, chunk);
    world_crate_broken(&w, 7);                                                                  /* again: nothing more to remember */
    CHECK(w.changes.count == WORLDCHANGES_MAX && w.changes.forgotten == 0);
    int kept = 0;
    for (long chunk = 1; chunk <= WORLDCHANGES_MAX; chunk++) kept += world_crate_is_broken(&w, chunk);
    CHECK(kept == WORLDCHANGES_MAX && !world_crate_is_broken(&w, WORLDCHANGES_MAX + 1));
    world_crate_broken(&w, WORLDCHANGES_MAX + 1);       /* full: chunk 1, the farthest behind, stands again */
    CHECK(!world_crate_is_broken(&w, 1) && world_crate_is_broken(&w, 2) && world_crate_is_broken(&w, WORLDCHANGES_MAX + 1));
    world_crate_broken(&w, 0);                          /* walking back to the start: now the far end is forgotten */
    CHECK(world_crate_is_broken(&w, 0) && !world_crate_is_broken(&w, WORLDCHANGES_MAX + 1) && w.changes.forgotten == 2);
}

static void test_shooting(void)
{
    static World w;
    Input in;
    calm_start(&w, &in, 1);
    const Player *p = &w.player;
    step(&w, &in, 1.0f, -1.0f, false);            /* gun up-right */
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(saw_event(&w, EVT_SHOT_FIRED, 0) && world_shots_active(&w) == 1);
    const Shot *s = NULL;                         /* borrowed: a look into the World's pool */
    for (int i = 0; i < SHOT_MAX; i++) if (w.shots[i].active) s = &w.shots[i];
    CHECK(s != NULL);
    if (s == NULL) return;
    CHECK(s->counts && s->dir.x == p->aim.x && s->dir.y == p->aim.y && s->dir.x > 0.0f && s->dir.y < 0.0f);
    /* It keeps its own direction when he turns, and flies at the shot speed. */
    const Vec2 before = s->pos, dir = s->dir;
    step(&w, &in, -1.0f, 0.0f, false);
    CHECK(s->dir.x == dir.x && s->dir.y == dir.y);
    CHECK(SDL_fabsf(vec2_length(vec2_sub(s->pos, before)) - tune.shot_speed * GAME_TICK_DT) < 0.01f);
    /* Out of the view it is gone, and an aimed shot that hit nothing is a miss. */
    bool missed = false;
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        step(&w, &in, 0.0f, 0.0f, false);
        missed = missed || saw_event(&w, EVT_SHOT_MISSED, -1);
    }
    CHECK(world_shots_active(&w) == 0 && missed && w.wave_misses == 1);
    /* A shot aimed at the land stops there. */
    step(&w, &in, 1.0f, 1.0f, false);
    step(&w, &in, 0.0f, 0.0f, true);
    for (int t = 0; t < 20; t++) step(&w, &in, 0.0f, 0.0f, false);
    CHECK(world_shots_active(&w) == 0 && w.wave_misses == 2);
    /* Never more aimed shots in flight than allowed while FIRE is held. */
    step(&w, &in, 1.0f, 0.0f, false);
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        CHECK(world_shots_active(&w) <= world_shot_limit(&w));
    }
    CHECK(world_shot_limit(&w) == tune.player_shots);
}

/* The mouse aims the gun at any angle and its left button fires, while the keys only walk. */
static void test_mouse(void)
{
    static World w;
    Input in;
    calm_start(&w, &in, 1);
    const Player *p = &w.player;
    /* Until it is used, the mouse aims nothing. */
    input_set_mouse(&in, 100.0f, 100.0f, false, false, false);
    step(&w, &in, 1.0f, 0.0f, false);
    CHECK(!p->mouse_aim && p->aim.x == 1.0f);
    /* Moved to a point up and to the right of him on the screen: the gun points straight at that point in the world. */
    const Vec2 on_screen = camera_to_screen(&w.camera, p->body.pos);
    input_set_mouse(&in, on_screen.x + 300.0f, on_screen.y - 400.0f, false, false, false);
    step(&w, &in, 0.0f, 0.0f, false);
    CHECK(p->mouse_aim && SDL_fabsf(p->aim.x - 0.6f) < 0.01f && SDL_fabsf(p->aim.y + 0.8f) < 0.01f);   /* a 3-4-5 triangle */
    CHECK(SDL_fabsf(p->cursor.x - (p->body.pos.x + 300.0f / tune.camera_zoom)) < 1.0f);   /* 300 units of screen are 300 / zoom of world */
    /* Walking LEFT does not turn the gun: he backs away, still aiming up-right. */
    const float x0 = p->body.pos.x;
    for (int t = 0; t < 20; t++) step(&w, &in, -1.0f, 0.0f, false);
    CHECK(p->body.pos.x < x0 - 100.0f && p->aim.x > 0.0f && p->aim.y < 0.0f && p->mouse_aim);
    /* The left button fires, the way the gun points. */
    input_set_mouse(&in, in.mouse_x, in.mouse_y, true, false, false);
    step(&w, &in, 0.0f, 0.0f, false);
    CHECK(saw_event(&w, EVT_SHOT_FIRED, -1) && world_shots_active(&w) == 1);
    input_set_mouse(&in, in.mouse_x, in.mouse_y, false, false, false);
    /* Left alone for a while, the mouse lets go and the keys aim again. */
    for (int t = 0; t < (int)((tune.mouse_aim_hold + 0.5f) * (float)GAME_TICK_RATE); t++) step(&w, &in, 0.0f, 0.0f, false);
    step(&w, &in, -1.0f, 0.0f, false);
    CHECK(!p->mouse_aim && p->aim.x == -1.0f && p->aim.y == 0.0f);
}

static void test_enemies(void)
{
    static World w;
    Input in;
    calm_start(&w, &in, 2);
    const Player *p = &w.player;
    tune.pickup_chance = 0.0f;                    /* (no pickups in this test; tuning_reset puts it back) */
    /* A walker on the flat to his right: it comes for him over the land. */
    const Vec2 right = vec2(p->body.pos.x + 220.0f, p->body.pos.y);
    CHECK(world_spawn_enemy(&w, ENEMY_WALKER, right) && world_enemies_alive(&w) == 1);
    run_ticks(&w, &in, 20);
    CHECK(w.enemies[0].body.pos.x < right.x && w.enemies[0].body.on_ground);
    /* One shot destroys it: the event, the points, a combo of 1. */
    step(&w, &in, 1.0f, 0.0f, false);
    bool shot = false;
    for (int t = 0; t < GAME_TICK_RATE && !shot; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        shot = saw_event(&w, EVT_ENEMY_SHOT, ENEMY_WALKER);
    }
    CHECK(shot && world_enemies_alive(&w) == 0 && w.score == tune.score_walker && w.combo.level == 1);
    /* A flyer straight after: the combo is 2 and it scores double. */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    CHECK(world_spawn_enemy(&w, ENEMY_FLYER, vec2(p->body.pos.x + 200.0f, p->body.pos.y)));
    shot = false;
    for (int t = 0; t < GAME_TICK_RATE / 2 && !shot; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        shot = saw_event(&w, EVT_ENEMY_SHOT, ENEMY_FLYER);
    }
    CHECK(shot && w.combo.level == 2 && w.score == tune.score_walker + tune.score_flyer * 2);
    /* A flyer high up comes down to him, and its touch costs a life; he comes back where he stood, invulnerable. */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    const float stood = p->body.pos.x;
    CHECK(world_spawn_enemy(&w, ENEMY_FLYER, vec2(p->body.pos.x + 300.0f, 200.0f)));
    bool hit = false;
    for (int t = 0; t < GAME_TICK_RATE * 8 && !hit; t++) {
        step(&w, &in, 0.0f, 0.0f, false);
        hit = saw_event(&w, EVT_PLAYER_HIT, -1);
    }
    CHECK(hit && !p->alive && w.lives == NORMAL_LIVES - 1 && world_enemies_alive(&w) == 0 && w.wave_life_lost && w.combo.level == 1);
    run_ticks(&w, &in, (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2);
    CHECK(p->alive && p->invuln > 0.0f && p->body.pos.x == stood);
    /* Invulnerable, a touch does nothing. */
    CHECK(world_spawn_enemy(&w, ENEMY_WALKER, p->body.pos));
    run_ticks(&w, &in, 2);
    CHECK(p->alive && w.lives == NORMAL_LIVES - 1);
    /* The last life: game over, then FIRE (after a moment) plays again. */
    w.lives = 1;
    w.player.invuln = 0.0f;
    run_ticks(&w, &in, (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 10);
    CHECK(w.phase == PHASE_GAME_OVER && w.lives == 0);
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(w.phase == PHASE_GAME_OVER);            /* too soon: a held FIRE can't skip the screen */
    run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
    w.hi_score = 1234;
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.lives == NORMAL_LIVES && w.score == 0 && w.hi_score == 1234);
    CHECK(w.player.body.pos.x == tune.player_start_x);
    tuning_reset(&tune);
}

static void test_waves(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    CHECK(world_wave_enemies(1) == tune.enemy_count_base && world_wave_enemies(2) > world_wave_enemies(1) && world_wave_enemies(9999) <= ENEMY_MAX);
    start_game(&w, 5, DIFFICULTY_NORMAL);
    flat(&w);
    settle(&w, &in);
    world_cheat_set_immortal(&w, true);           /* (so the test's figure outlives the wave) */
    /* Wave 1 brings its enemies one by one, walkers only. Near the start of the world there is
     * no room on the left, so every one arrives outside the view on the right. */
    int arrived = 0;
    bool all_from_right = true;
    for (int t = 0; t < GAME_TICK_RATE * 30 && w.enemies_to_spawn > 0; t++) {
        const int before = world_enemies_alive(&w);
        run_ticks(&w, &in, 1);
        for (int i = 0; i < ENEMY_MAX; i++) CHECK(!w.enemies[i].active || w.enemies[i].kind == ENEMY_WALKER);
        if (world_enemies_alive(&w) > before) {
            arrived++;
            Vec2 view_min, view_max;
            camera_view(&w.camera, &view_min, &view_max);
            bool outside = false;
            for (int i = 0; i < ENEMY_MAX; i++) outside = outside || (w.enemies[i].active && w.enemies[i].body.pos.x > view_max.x);
            all_from_right = all_from_right && outside;
        }
    }
    CHECK(w.enemies_to_spawn == 0 && arrived > 1 && all_from_right);
    /* Every enemy gone: the wave is cleared, pays its bonus, and the next begins. */
    world_cheat_clear_wave(&w);
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_WAVE_CLEARED, -1) && w.score == tune.wave_clear_bonus);
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO && w.enemies_to_spawn == world_wave_enemies(2));
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 3 && w.cheated && !world_hiscore_counts(&w) && w.events.items[w.events.count - 1].cheated);
}

static void test_pickups(void)
{
    static World w;
    Input in;
    calm_start(&w, &in, 3);
    const Player *p = &w.player;
    /* A pickup dropped a little way off pops up, falls to the land and lies there. */
    CHECK(world_drop_pickup(&w, PICKUP_SPREAD, vec2(p->body.pos.x + 150.0f, p->body.pos.y - 100.0f)) && saw_event(&w, EVT_PICKUP_DROPPED, PICKUP_SPREAD));
    run_ticks(&w, &in, GAME_TICK_RATE * 2);
    CHECK(w.pickups[0].active && w.pickups[0].body.on_ground && p->weapon == WEAPON_PLAIN);
    /* Walking onto it takes it: SPREAD fires three shots at once, only one of them "aimed". */
    bool taken = false;
    for (int t = 0; t < GAME_TICK_RATE * 2 && !taken; t++) {
        step(&w, &in, 1.0f, 0.0f, false);
        taken = saw_event(&w, EVT_PICKUP_TAKEN, PICKUP_SPREAD);
    }
    CHECK(taken && !w.pickups[0].active && p->weapon == WEAPON_SPREAD && p->weapon_time > tune.weapon_time - 1.0f);
    step(&w, &in, 0.0f, 0.0f, true);
    int aimed = 0;
    for (int i = 0; i < SHOT_MAX; i++) aimed += w.shots[i].active && w.shots[i].counts;
    CHECK(world_shots_active(&w) == 3 && aimed == 1 && saw_event(&w, EVT_SHOT_FIRED, WEAPON_SPREAD));
    /* RAPID replaces it: more shots allowed, and it runs out after weapon_time. */
    CHECK(world_drop_pickup(&w, PICKUP_RAPID, p->body.pos));
    run_ticks(&w, &in, 1);
    CHECK(p->weapon == WEAPON_RAPID && world_shot_limit(&w) == tune.player_shots + tune.rapid_extra_shots);
    bool ended = false;
    for (int t = 0; t < (int)((tune.weapon_time + 1.0f) * (float)GAME_TICK_RATE) && !ended; t++) {
        run_ticks(&w, &in, 1);
        ended = saw_event(&w, EVT_WEAPON_ENDED, WEAPON_RAPID);
    }
    CHECK(ended && p->weapon == WEAPON_PLAIN && world_shot_limit(&w) == tune.player_shots);
    /* A + pickup is points; one nobody takes fades away; one that falls in water sinks. */
    const int before = w.score;
    CHECK(world_drop_pickup(&w, PICKUP_POINTS, p->body.pos));
    run_ticks(&w, &in, 1);
    CHECK(w.score == before + tune.score_pickup);
    ground_water(&w.ground, 1400.0f, 1600.0f, tune.land_water_depth);
    CHECK(world_drop_pickup(&w, PICKUP_POINTS, vec2(900.0f, 300.0f)) && world_drop_pickup(&w, PICKUP_POINTS, vec2(1500.0f, 300.0f)));
    run_ticks(&w, &in, GAME_TICK_RATE * 3);
    CHECK(w.pickups[0].active && !w.pickups[1].active);
    run_ticks(&w, &in, (int)((tune.pickup_life + 1.0f) * (float)GAME_TICK_RATE));
    CHECK(!w.pickups[0].active && w.score == before + tune.score_pickup);
}

/* A game played by the bot, with the shipped achievements and the stats
 * listening on a real bus; the same inputs play the same game. */
static void test_bot_session(void)
{
    tuning_reset(&tune);       /* the real world: its land, its crates and platforms */
    char path[1024];
    static Achievements ach;   /* static: keep it off the stack */
    if (!asset_path(path, sizeof path, "data/achievements.txt") || !achievements_load_defs(&ach, path)) {
        CHECK(false);
        return;
    }
    Stats stats;
    stats_init(&stats);
    EventBus bus;
    event_bus_init(&bus);
    event_bus_subscribe(&bus, achievements_listener, &ach);
    event_bus_subscribe(&bus, stats_listener, &stats);

    static World a, b;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 2027 };
    world_start(&a, &setup);
    world_start(&b, &setup);
    event_bus_dispatch(&bus, &a.events);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    int popped = 0, enemies = 0;
    for (int t = 0; t < GAME_TICK_RATE * 90; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
        event_bus_dispatch(&bus, &a.events);
        for (int i = 0; i < a.events.count; i++) enemies += a.events.items[i].type == EVT_ENEMY_SHOT;
        while (achievements_pop_unlocked(&ach) >= 0) popped++;
    }
    CHECK(a.score == b.score && a.wave == b.wave && a.lives == b.lives && a.player.body.pos.x == b.player.body.pos.x);
    CHECK(a.camera.pos.x == b.camera.pos.x && same_bytes(a.ground.y, b.ground.y, sizeof a.ground.y));   /* the same world round them, too */
    CHECK(enemies > 20 && stats.value[STAT_ENEMIES] == enemies && stats.value[STAT_GAMES] >= 1 && stats.value[STAT_TOTAL_SCORE] > 0);
    CHECK(achievements_find(&ach, "first_steps") == 0 && ach.unlocked[0]);
    int first = achievements_find(&ach, "first_blood");
    CHECK(first >= 0 && ach.unlocked[first] && popped == achievements_unlocked_count(&ach));
    CHECK(a.events.dropped == 0);
}

static void test_settings_and_unlocks(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    world_cheat_set_immortal(&w, true);
    world_cheat_set_immortal(&w, false);
    CHECK(w.cheated);                             /* once cheated, always cheated */
    start_game(&w, 3, DIFFICULTY_NORMAL);
    world_set_speed(&w, 85);
    world_set_speed(&w, 100);
    CHECK(w.speed_percent == 85 && !world_hiscore_counts(&w));
    world_apply_autofire(&w, &in);
    CHECK(in.down[ACTION_FIRE] && in.pressed[ACTION_FIRE]);
    CHECK(world_music_intensity(&w) >= 0.0f && world_music_intensity(&w) <= 1.0f);
    /* The figures are earned by reaching waves, never in a cheated game. */
    GameEvent e = { .type = EVT_WAVE_STARTED, .wave = tune.ship_unlock_wave };
    CHECK(ship_unlocked_by(SHIP_FAST, &e) && !ship_unlocked_by(SHIP_HEAVY, &e) && !ship_unlocked_by(SHIP_BALANCED, &e));
    e.wave = tune.ship_unlock_wave * 2;
    CHECK(ship_unlocked_by(SHIP_HEAVY, &e));
    e.cheated = true;
    CHECK(!ship_unlocked_by(SHIP_HEAVY, &e));
    char wave[16];
    SDL_snprintf(wave, sizeof wave, "WAVE %d ", tune.ship_unlock_wave);
    CHECK(SDL_strstr(ship_def(SHIP_FAST)->unlock_text, wave) != NULL);
    SDL_snprintf(wave, sizeof wave, "WAVE %d ", tune.ship_unlock_wave * 2);
    CHECK(SDL_strstr(ship_def(SHIP_HEAVY)->unlock_text, wave) != NULL);
    GameSetup heavy = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 1, .ship = SHIP_HEAVY };
    world_start(&w, &heavy);
    CHECK(world_shot_limit(&w) == tune.player_shots + tune.ship_extra_shots[SHIP_HEAVY] && world_shot_limit(&w) <= SHOT_MAX);
}

/* Every word the game puts on screen has a glyph of its own in the vector
 * font: printable ASCII (render/vecfont.h). A control character would draw
 * nothing and a byte past ASCII (an accented letter) a '?'. */
static bool drawable(const char *s)
{
    return vecfont_drawable(s);
}

static void test_words(void)
{
    CHECK(howto_page_count() >= 1);
    for (int p = 0; p < howto_page_count(); p++) {
        CHECK(drawable(howto_title(p)) && howto_line_count(p) >= 1);
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_name(p, l)) && drawable(howto_line(p, l)));
    }
    /* The JUMP, FIRE and PAUSE rows print the keys bound now (KEYS rows). */
    Input in;
    input_init(&in);
    char words[64];
    for (int p = 0; p < howto_page_count(); p++) {
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_key_words(&in, p, l, words, sizeof words)));
    }
    Action jump = ACTION_COUNT;
    CHECK(howto_keys_action(0, 1, &jump) && jump == ACTION_JUMP && SDL_strcmp(howto_key_words(&in, 0, 1, words, sizeof words), "SPACE") == 0);
    input_shutdown(&in);
    for (int m = 0; m < MODE_COUNT; m++) CHECK(drawable(game_mode_name((GameMode)m)) && drawable(game_mode_about((GameMode)m)));
    for (int s = 0; s < SHIP_COUNT; s++) {
        const ShipDef *d = ship_def((ShipType)s);
        CHECK(drawable(d->name) && drawable(d->about) && drawable(d->unlock_text));
    }
    CHECK(drawable(weapon_name(WEAPON_SPREAD)) && drawable(weapon_name(WEAPON_RAPID)) && weapon_name(WEAPON_PLAIN)[0] == '\0');
}

int main(void)
{
    printf("test_arena\n");
    test_start_and_gravity();
    test_walking_and_jumping();
    test_water();
    test_camera_and_world();
    test_objects();
    test_broken_crates_are_forgotten_farthest_first();
    test_shooting();
    test_mouse();
    test_enemies();
    test_waves();
    test_death_between_waves();
    test_pickups();
    test_bot_session();
    test_settings_and_unlocks();
    test_words();
    return test_finish();
}
