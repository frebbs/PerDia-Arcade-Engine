/* =============================================================================
 * tests/test_rooms.c: the rooms game's rules, run headless
 *
 * The World needs only an Input struct (filled in by hand) and a fixed dt,
 * so these tests play in milliseconds: no window, no GPU. 'static World'
 * everywhere: a World is big (the particle pool, the event queue), so it
 * lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/paths.h"
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "systems/achievements.h"
#include "systems/stats.h"
#include "render/vecfont.h"   /* vecfont_drawable */

/* One tick with the given push on the move keys and FIRE held or not. */
static void step(World *w, Input *in, float move_x, float move_y, bool fire)
{
    fake_input(in, fire, move_x);
    in->move_y = move_y;
    world_update(w, in, GAME_TICK_DT);
}

/* Past the intro, with the room emptied of crawlers but one kept far away
 * in a corner (so the room is not "cleared"), and crawlers made to stand
 * still: their speed is set to 0 (the caller puts the tuning back with
 * tuning_reset when it is done). */
static void quiet_room(World *w, Input *in)
{
    run_ticks(w, in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies[i].active = false;
    world_spawn_enemy(w, tilemap_cell_center(&w->room, 1, 1));
    tune.enemy_speed = 0.0f;
}

static void test_start(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1) && world_hiscore_counts(&w));
    /* The room: 32 x 17 cells filling the screen under the HUD strip; the hero on its mark, on open floor. */
    CHECK(w.room.cols == ROOM_COLS && w.room.rows == ROOM_ROWS && w.room.origin.y >= tune.hud_strip_height);
    CHECK(w.room.origin.y + (float)ROOM_ROWS * w.room.cell == (float)GAME_HEIGHT && (float)ROOM_COLS * w.room.cell == (float)GAME_WIDTH);
    Vec2 mark = { 0 };
    CHECK(tilemap_find(&w.room, 'P', &mark) && w.player.pos.x == mark.x && w.player.pos.y == mark.y && w.player.alive);
    CHECK(w.player.aim.x == 1.0f && !tilemap_box_blocked(&w.room, w.player.pos, tune.player_size * 0.5f));
    /* Its crawlers: as many as the room should hold, on open floor, none near him. */
    CHECK(world_enemies_alive(&w) == world_wave_enemies(1) && world_wave_enemies(1) == tune.enemy_count_base);
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (!w.enemies[i].active) continue;
        CHECK(!tilemap_box_blocked(&w.room, w.enemies[i].pos, tune.enemy_size * 0.5f));
        CHECK(vec2_length(vec2_sub(w.enemies[i].pos, w.player.pos)) >= tune.enemy_start_distance);
    }
    CHECK(world_wave_enemies(2) > world_wave_enemies(1) && world_wave_enemies(9999) <= ENEMY_MAX);
    CHECK(world_room_layout(1) == 0 && world_room_layout(2) == 1 && world_room_layout(ROOM_LAYOUTS + 1) == 0);
}

/* Eight ways at one speed; the walls stop him and he slides along them. */
static void test_walking_and_walls(void)
{
    static const float WAYS[8][2] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    const float per_tick = tune.player_speed * GAME_TICK_DT;   /* the balanced hero: x1 */
    for (int k = 0; k < 8; k++) {
        start_game(&w, 1, DIFFICULTY_NORMAL);
        const Vec2 from = w.player.pos;
        for (int t = 0; t < 10; t++) step(&w, &in, WAYS[k][0], WAYS[k][1], false);
        const Vec2 moved = vec2_sub(w.player.pos, from);
        CHECK(SDL_fabsf(vec2_length(moved) - per_tick * 10.0f) < 0.01f);   /* a diagonal is not faster */
        const float push = SDL_sqrtf(WAYS[k][0] * WAYS[k][0] + WAYS[k][1] * WAYS[k][1]);
        CHECK(SDL_fabsf(w.player.aim.x - WAYS[k][0] / push) < 0.001f && SDL_fabsf(w.player.aim.y - WAYS[k][1] / push) < 0.001f);
        const Vec2 aim = w.player.aim, at = w.player.pos;
        step(&w, &in, 0.0f, 0.0f, false);                                   /* standing still he keeps facing that way */
        CHECK(w.player.pos.x == at.x && w.player.pos.y == at.y && w.player.aim.x == aim.x && w.player.aim.y == aim.y);
    }
    /* Into the right-hand wall for far longer than the room is wide: he stops at it, never inside a wall... */
    start_game(&w, 1, DIFFICULTY_NORMAL);
    quiet_room(&w, &in);
    const float half = tune.player_size * 0.5f;
    for (int t = 0; t < GAME_TICK_RATE * 8; t++) {
        step(&w, &in, 1.0f, 0.0f, false);
        CHECK(!tilemap_box_blocked(&w.room, w.player.pos, half));
    }
    const float wall_x = w.player.pos.x;
    CHECK(wall_x > (float)GAME_WIDTH - w.room.cell * 2.0f && wall_x + half <= (float)GAME_WIDTH - w.room.cell + 0.01f);
    /* ...and pushing into it at a slant he slides down along it into the corner. */
    const float y0 = w.player.pos.y;
    for (int t = 0; t < GAME_TICK_RATE * 8; t++) step(&w, &in, 1.0f, 1.0f, false);
    CHECK(SDL_fabsf(w.player.pos.x - wall_x) < 1.0f && w.player.pos.y > y0 + 100.0f && !tilemap_box_blocked(&w.room, w.player.pos, half));
    tuning_reset(&tune);
}

static void test_shooting(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 1, DIFFICULTY_NORMAL);
    quiet_room(&w, &in);
    /* A shot flies the way he faces and stops at the wall: a miss. */
    step(&w, &in, 0.0f, -1.0f, false);
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(saw_event(&w, EVT_SHOT_FIRED, -1) && world_shots_active(&w) == 1);
    const Shot *s = NULL;                         /* borrowed: a look into the World's pool */
    for (int i = 0; i < SHOT_MAX; i++) if (w.shots[i].active) s = &w.shots[i];
    CHECK(s != NULL && s->dir.x == 0.0f && s->dir.y == -1.0f);
    bool missed = false;
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {
        step(&w, &in, 0.0f, 0.0f, false);
        missed = missed || saw_event(&w, EVT_SHOT_MISSED, -1);
        for (int i = 0; i < SHOT_MAX; i++) CHECK(!w.shots[i].active || !tilemap_solid_at(&w.room, w.shots[i].pos));   /* never inside a wall */
    }
    CHECK(missed && world_shots_active(&w) == 0 && w.wave_misses == 1);
    /* A crawler in the open to his right: one shot, the event, the points. */
    CHECK(world_spawn_enemy(&w, vec2(w.player.pos.x + 240.0f, w.player.pos.y)));
    step(&w, &in, 1.0f, 0.0f, false);
    bool shot = false;
    for (int t = 0; t < GAME_TICK_RATE && !shot; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        shot = saw_event(&w, EVT_ENEMY_SHOT, 1);
    }
    CHECK(shot && world_enemies_alive(&w) == 1 && w.score == tune.score_enemy && w.combo.level == 1);
    /* Never more shots in flight than allowed. */
    for (int t = 0; t < GAME_TICK_RATE; t++) {
        step(&w, &in, 0.0f, 0.0f, true);
        CHECK(world_shots_active(&w) <= world_shot_limit(&w));
    }
    CHECK(world_shot_limit(&w) == tune.player_shots);
    tuning_reset(&tune);
}

static void test_crawlers_and_lives(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 2, DIFFICULTY_NORMAL);
    /* During the intro the crawlers wait; then they come for him and never enter a wall. */
    const Vec2 waiting = w.enemies[0].pos;
    run_ticks(&w, &in, 10);
    CHECK(w.enemies[0].pos.x == waiting.x && w.enemies[0].pos.y == waiting.y);
    bool hit = false;
    for (int t = 0; t < GAME_TICK_RATE * 60 && !hit; t++) {
        run_ticks(&w, &in, 1);
        hit = saw_event(&w, EVT_PLAYER_HIT, -1);
        for (int i = 0; i < ENEMY_MAX; i++) CHECK(!w.enemies[i].active || !tilemap_box_blocked(&w.room, w.enemies[i].pos, tune.enemy_size * 0.5f));
    }
    /* One reaches him (he just stood there): a life is lost, it goes too, he comes back on his mark invulnerable. */
    CHECK(hit && !w.player.alive && w.lives == NORMAL_LIVES - 1 && w.wave_life_lost && world_enemies_alive(&w) == world_wave_enemies(1) - 1);
    run_ticks(&w, &in, (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2);
    Vec2 mark = { 0 };
    tilemap_find(&w.room, 'P', &mark);
    CHECK(w.player.alive && w.player.invuln > 0.0f && w.player.pos.x == mark.x && w.player.pos.y == mark.y);
    /* The last life: game over, then FIRE (after a moment) plays again. */
    w.lives = 1;
    w.player.invuln = 0.0f;
    CHECK(world_spawn_enemy(&w, w.player.pos));
    run_ticks(&w, &in, (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 10);
    CHECK(w.phase == PHASE_GAME_OVER && w.lives == 0);
    run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
    step(&w, &in, 0.0f, 0.0f, true);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.lives == NORMAL_LIVES && w.score == 0);
}

static void test_rooms_in_turn(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 5, DIFFICULTY_NORMAL);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    const char first_room = w.room.cells[3][6];   /* a pillar in layout 0 */
    world_cheat_clear_wave(&w);
    CHECK(w.cheated && world_enemies_alive(&w) == 0);
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_WAVE_CLEARED, -1) && w.score == tune.wave_clear_bonus);
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    /* The next room: another layout, more crawlers, the hero back on its mark. */
    Vec2 mark = { 0 };
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO && world_enemies_alive(&w) == world_wave_enemies(2));
    CHECK(first_room == '#' && w.room.cells[3][6] != '#' && tilemap_find(&w.room, 'P', &mark) && w.player.pos.x == mark.x);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 3 && !world_hiscore_counts(&w));
    /* CLASSIC puts the crawlers in the same places whatever the seed; ENDLESS follows the seed. */
    static World a, b;
    for (int mode = MODE_CLASSIC; mode <= MODE_ENDLESS; mode++) {
        GameSetup sa = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 1 }, sb = sa;
        sb.seed = 2;
        world_start(&a, &sa);
        world_start(&b, &sb);
        bool same = true;
        for (int i = 0; i < ENEMY_MAX; i++) same = same && a.enemies[i].active == b.enemies[i].active && a.enemies[i].pos.x == b.enemies[i].pos.x && a.enemies[i].pos.y == b.enemies[i].pos.y;
        CHECK(same == (mode == MODE_CLASSIC));
    }
}

/* The smallest rooms the tuning file may ask for still hold everything: a
 * chest in every room but the hero's, and the key beside (not on top of)
 * the second room's chest. "map_room_min = 3" is clamped up to the list's
 * minimum, so the 3 by 3 room where the two shared one cell cannot be made. */
static void test_smallest_rooms(void)
{
    static World w;
    CHECK(tuning_parse(&tune, "map_room_min = 3\nmap_room_max = 3\n") == 2);
    CHECK(tune.map_room_min >= 4);
    tune.map_room_max = tune.map_room_min;   /* every room as small as it can be */
    int with_key = 0;
    for (Uint64 seed = 1; seed <= 12; seed++) {
        const GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = seed };
        world_start(&w, &setup);
        int keys = 0;
        for (int row = 0; row < w.room.rows; row++) {
            for (int col = 0; col < w.room.cols; col++) keys += tilemap_get(&w.room, col, row) == 'K' ? 1 : 0;
        }
        CHECK(world_chests_left(&w) == w.room_count - 1);
        CHECK(keys == (w.room_count >= 3 ? 1 : 0));
        with_key += keys;
    }
    CHECK(with_key > 0);   /* (the case was really tried) */
    tuning_reset(&tune);
}

/* ENDLESS: a generated map of rooms and corridors, bigger than the screen. */
static void test_generated_map(void)
{
    static World w, same;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 7 };
    world_start(&w, &setup);
    world_start(&same, &setup);
    CHECK(w.generated && w.room.cols == tune.map_cols && w.room.rows == tune.map_rows && w.room_count >= 2);
    CHECK(SDL_memcmp(w.room.cells, same.room.cells, sizeof w.room.cells) == 0);              /* the same seed: the same map */
    /* The hero in the middle of the first room; a chest in every other room; the camera on him, inside the map. */
    const Vec2 first = map_room_center(&w.room, &w.rooms[0]);
    CHECK(w.player.pos.x == first.x && w.player.pos.y == first.y && world_chests_left(&w) == w.room_count - 1);
    Vec2 lo, hi;
    camera_view(&w.camera, &lo, &hi);
    CHECK(lo.x >= -0.01f && lo.y >= -0.01f && hi.x <= (float)w.room.cols * w.room.cell + 0.01f && hi.y <= (float)w.room.rows * w.room.cell + 0.01f);
    CHECK(w.player.pos.x > lo.x && w.player.pos.x < hi.x && w.player.pos.y > lo.y && w.player.pos.y < hi.y);
    /* The crawlers: all placed, on plain floor, and every one can reach him. */
    static FlowField f;
    flow_build(&f, &w.room, w.player.pos);
    CHECK(world_enemies_alive(&w) == world_wave_enemies(1));
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (!w.enemies[i].active) continue;
        CHECK(!tilemap_box_blocked(&w.room, w.enemies[i].pos, tune.enemy_size * 0.5f) && flow_steps(&f, &w.room, w.enemies[i].pos) != FLOW_UNREACHABLE);
    }
    /* A crawler in the farthest room finds its way to him round the walls (he is made immortal so it can arrive). */
    Input in;
    memset(&in, 0, sizeof in);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    for (int i = 0; i < ENEMY_MAX; i++) w.enemies[i].active = false;
    world_spawn_enemy(&w, map_room_center(&w.room, &w.rooms[w.room_count - 1]));
    w.cheat_immortal = true;
    const Enemy *crawler = NULL;
    for (int i = 0; i < ENEMY_MAX; i++) if (w.enemies[i].active) crawler = &w.enemies[i];
    CHECK(crawler != NULL);
    int ticks = 0;
    while (crawler != NULL && vec2_length(vec2_sub(crawler->pos, w.player.pos)) > 80.0f && ticks < GAME_TICK_RATE * 240) {
        run_ticks(&w, &in, 1);
        ticks++;
    }
    CHECK(ticks < GAME_TICK_RATE * 240 && w.player.alive);
    /* CLASSIC keeps its hand-made rooms: one screen, no chests. */
    start_game(&w, 7, DIFFICULTY_NORMAL);
    CHECK(!w.generated && w.room.cols == ROOM_COLS && world_chests_left(&w) == 0 && w.camera.pos.x == (float)GAME_WIDTH * 0.5f);
}

/* A crawler in a maze of corridors one cell wide (put in place of a
 * CLASSIC room) follows it round every corner to the hero without once
 * being stopped by a wall and wandering off. */
static void test_crawler_in_maze(void)
{
    static const char *const MAZE[] = {
        "###########",
        "#P........#",
        "#########.#",
        "#.........#",
        "#.#########",
        "#.........#",
        "#########.#",
        "#.........#",
        "###########",
    };
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 3, DIFFICULTY_NORMAL);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    CHECK(tilemap_from_text(&w.room, MAZE, 9, w.room.cell, w.room.origin));
    for (int i = 0; i < ENEMY_MAX; i++) w.enemies[i].active = false;
    w.player.pos = tilemap_cell_center(&w.room, 1, 1);
    w.to_hero.valid = false;   /* a new map: the flow is built again on the next tick */
    w.cheat_immortal = true;
    CHECK(world_spawn_enemy(&w, tilemap_cell_center(&w.room, 1, 7)));
    const Enemy *crawler = NULL;
    for (int i = 0; i < ENEMY_MAX; i++) if (w.enemies[i].active) crawler = &w.enemies[i];
    CHECK(crawler != NULL);
    int ticks = 0;
    bool wandered = false;
    while (crawler != NULL && vec2_length(vec2_sub(crawler->pos, w.player.pos)) > 30.0f && ticks < GAME_TICK_RATE * 60) {
        run_ticks(&w, &in, 1);
        wandered = wandered || crawler->wander_time > 0.0f;
        ticks++;
    }
    /* 38 cells of 60 units at 150 a second (or more): under 16 seconds, with a little to line up at each turn. */
    CHECK(!wandered && ticks < GAME_TICK_RATE * 18);
}

/* The mouse: it turns the hero, a left click walks him there round the
 * walls, the right button fires; walking onto a chest opens it. */
static void test_mouse_and_chests(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 7 };
    world_start(&w, &setup);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    for (int i = 0; i < ENEMY_MAX; i++) w.enemies[i].active = false;
    world_spawn_enemy(&w, map_room_center(&w.room, &w.rooms[w.room_count - 1]));   /* one kept, standing still, so the map is not "cleared" */
    tune.enemy_speed = 0.0f;
    /* Before the mouse is used the keys turn him; once it moves, he faces the pointer. */
    CHECK(!w.player.mouse_aim && w.player.aim.x == 1.0f);
    Vec2 at = camera_to_screen(&w.camera, vec2(w.player.pos.x, w.player.pos.y - 100.0f));    /* straight above him */
    input_set_mouse(&in, at.x + 50.0f, at.y, false, false, false);   /* the first place the mouse is seen at is not yet a move... */
    run_ticks(&w, &in, 1);
    CHECK(!w.player.mouse_aim);
    input_set_mouse(&in, at.x, at.y, false, false, false);           /* ...from there to here is */
    run_ticks(&w, &in, 1);
    CHECK(w.player.mouse_aim && SDL_fabsf(w.player.aim.x) < 0.001f && w.player.aim.y < -0.999f && !w.player.has_goal);
    /* The right button fires (that way). */
    input_set_mouse(&in, at.x, at.y, false, true, false);
    run_ticks(&w, &in, 1);
    int shots = 0;
    for (int i = 0; i < SHOT_MAX; i++) shots += w.shots[i].active;
    CHECK(shots == 1 && saw_event(&w, EVT_SHOT_FIRED, -1));
    /* A click on a wall is not a place to go. */
    at = camera_to_screen(&w.camera, tilemap_cell_center(&w.room, 0, 0));
    input_set_mouse(&in, at.x, at.y, true, false, false);
    run_ticks(&w, &in, 1);
    CHECK(!w.player.has_goal);
    input_set_mouse(&in, at.x, at.y, false, false, false);
    run_ticks(&w, &in, 1);
    /* A click on the chest in the next room: he walks there (never through a wall) and opens it. */
    const int chests = world_chests_left(&w), score = w.score;
    const Vec2 chest = tilemap_cell_center(&w.room, w.rooms[1].col + 1, w.rooms[1].row + 1);
    CHECK(tilemap_get(&w.room, w.rooms[1].col + 1, w.rooms[1].row + 1) == 'C');
    at = camera_to_screen(&w.camera, chest);
    input_set_mouse(&in, at.x, at.y, true, false, false);
    run_ticks(&w, &in, 1);
    CHECK(w.player.has_goal && w.player.goal.x == chest.x && w.player.goal.y == chest.y);
    bool opened = false;
    for (int t = 0; t < GAME_TICK_RATE * 120 && !opened; t++) {
        input_set_mouse(&in, in.mouse_x, in.mouse_y, false, false, false);
        run_ticks(&w, &in, 1);
        CHECK(!tilemap_box_blocked(&w.room, w.player.pos, tune.player_size * 0.5f));
        opened = saw_event(&w, EVT_CHEST_OPENED, -1);
    }
    CHECK(opened && world_chests_left(&w) == chests - 1 && w.score >= score + tune.score_chest);
    CHECK(tilemap_get(&w.room, w.rooms[1].col + 1, w.rooms[1].row + 1) == '.');
    for (int t = 0; t < GAME_TICK_RATE * 2; t++) {                       /* he carries on to the very spot, then stops */
        input_set_mouse(&in, in.mouse_x, in.mouse_y, false, false, false);
        run_ticks(&w, &in, 1);
    }
    CHECK(!w.player.has_goal && vec2_length(vec2_sub(w.player.pos, chest)) < 12.0f);
    /* The keys take over from a click. */
    at = camera_to_screen(&w.camera, map_room_center(&w.room, &w.rooms[0]));
    input_set_mouse(&in, at.x, at.y, true, false, false);
    run_ticks(&w, &in, 1);
    CHECK(w.player.has_goal);
    input_set_mouse(&in, at.x, at.y, false, false, false);
    step(&w, &in, 1.0f, 0.0f, false);
    CHECK(!w.player.has_goal);
    tuning_reset(&tune);
}

/* Pick up, carry, use: the key and the locked chest; the hero says what he finds. */
static void test_key_and_lock(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 7 };
    world_start(&w, &setup);
    run_ticks(&w, &in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
    for (int i = 0; i < ENEMY_MAX; i++) w.enemies[i].active = false;
    world_spawn_enemy(&w, map_room_center(&w.room, &w.rooms[0]));
    tune.enemy_speed = 0.0f;
    w.cheat_immortal = true;
    Vec2 key = { 0 }, locked = { 0 };
    CHECK(w.room_count >= 3 && tilemap_find(&w.room, 'K', &key) && tilemap_find(&w.room, 'G', &locked) && w.carried.count == 0);
    CHECK(SDL_strcmp(world_thing_name('G'), "LOCKED CHEST") == 0 && world_thing_name('.') == NULL && world_thing_name('#') == NULL);
    const int chests = world_chests_left(&w);
    /* Onto the locked chest with empty hands: it stays shut and he says so, once. */
    w.player.pos = locked;
    run_ticks(&w, &in, 1);
    CHECK(speech_active(&w.said) && SDL_strstr(w.said.text, "LOCKED") != NULL && world_chests_left(&w) == chests && !saw_event(&w, EVT_CHEST_OPENED, -1));
    w.said.time_left = 0.0f;
    run_ticks(&w, &in, 1);
    CHECK(!speech_active(&w.said));                       /* still standing on it: not said again */
    /* Onto the key: carried, gone from the map. */
    w.player.pos = key;
    run_ticks(&w, &in, 1);
    CHECK(saw_event(&w, EVT_KEY_TAKEN, -1) && inventory_count_of(&w.carried, ITEM_KEY) == 1 && !tilemap_find(&w.room, 'K', &key));
    /* A click on it in the row of carried things: he speaks of it, and does not set off walking. */
    const InventoryBar bar = world_inventory_bar();
    const Vec2 slot = inventory_slot_center(&bar, 0);
    input_set_mouse(&in, slot.x + 3.0f, slot.y, false, false, false);
    input_set_mouse(&in, slot.x, slot.y, true, false, false);
    run_ticks(&w, &in, 1);
    CHECK(!w.player.has_goal && SDL_strstr(w.said.text, "A KEY. IT MUST") != NULL);
    input_set_mouse(&in, slot.x, slot.y, false, false, false);
    /* Back to the locked chest with the key: open, the key used up, the big prize. */
    const int score = w.score;
    w.player.pos = locked;
    run_ticks(&w, &in, 1);
    CHECK(saw_event(&w, EVT_CHEST_OPENED, 1) && w.carried.count == 0 && world_chests_left(&w) == chests - 1 && w.score >= score + tune.score_gold_chest);
    /* The next map starts with empty hands. */
    inventory_add(&w.carried, ITEM_KEY);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 2 && w.carried.count == 0);
    tuning_reset(&tune);
}

/* A game played by the bot, with the shipped achievements and the stats
 * listening on a real bus; the same inputs play the same game. */
static void test_bot_session(void)
{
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
    CHECK(a.score == b.score && a.wave == b.wave && a.lives == b.lives && a.player.pos.x == b.player.pos.x);
    CHECK(enemies > 5 && stats.value[STAT_ENEMIES] == enemies && stats.value[STAT_GAMES] >= 1 && stats.value[STAT_TOTAL_SCORE] > 0);
    int first = achievements_find(&ach, "first_crawler");
    CHECK(achievements_find(&ach, "first_steps") == 0 && ach.unlocked[0] && first >= 0 && ach.unlocked[first]);
    CHECK(popped == achievements_unlocked_count(&ach) && a.events.dropped == 0);
}

/* Every word the game puts on screen has a glyph of its own in the vector
 * font: printable ASCII (render/vecfont.h). A control character would draw
 * nothing and a byte past ASCII (an accented letter) a '?'. */
static bool drawable(const char *s)
{
    return vecfont_drawable(s);
}

static void test_words_and_unlocks(void)
{
    CHECK(howto_page_count() >= 1);
    for (int p = 0; p < howto_page_count(); p++) {
        CHECK(drawable(howto_title(p)) && howto_line_count(p) >= 1);
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_name(p, l)) && drawable(howto_line(p, l)));
    }
    for (int m = 0; m < MODE_COUNT; m++) CHECK(drawable(game_mode_name((GameMode)m)) && drawable(game_mode_about((GameMode)m)));
    for (int s = 0; s < SHIP_COUNT; s++) {
        const ShipDef *d = ship_def((ShipType)s);
        CHECK(drawable(d->name) && drawable(d->about) && drawable(d->unlock_text));
    }
    GameEvent e = { .type = EVT_WAVE_STARTED, .wave = tune.ship_unlock_wave };
    CHECK(ship_unlocked_by(SHIP_FAST, &e) && !ship_unlocked_by(SHIP_HEAVY, &e) && !ship_unlocked_by(SHIP_BALANCED, &e));
    e.wave = tune.ship_unlock_wave * 2;
    CHECK(ship_unlocked_by(SHIP_HEAVY, &e));
    e.cheated = true;
    CHECK(!ship_unlocked_by(SHIP_HEAVY, &e));
    char room[16];
    SDL_snprintf(room, sizeof room, "ROOM %d ", tune.ship_unlock_wave);
    CHECK(SDL_strstr(ship_def(SHIP_FAST)->unlock_text, room) != NULL);
    SDL_snprintf(room, sizeof room, "ROOM %d ", tune.ship_unlock_wave * 2);
    CHECK(SDL_strstr(ship_def(SHIP_HEAVY)->unlock_text, room) != NULL);
}

int main(void)
{
    printf("test_rooms\n");
    test_start();
    test_walking_and_walls();
    test_shooting();
    test_crawlers_and_lives();
    test_rooms_in_turn();
    test_generated_map();
    test_smallest_rooms();
    test_crawler_in_maze();
    test_mouse_and_chests();
    test_key_and_lock();
    test_bot_session();
    test_words_and_unlocks();
    return test_finish();
}
