/* =============================================================================
 * The game's own tests: its rules, run headless
 *
 * The World needs only an Input struct (filled in by hand) and a fixed dt,
 * so these tests play whole games in milliseconds: no window, no GPU.
 * 'static World' everywhere: a World can grow big (pools, the event queue),
 * so it lives in the program's static memory, not on the stack.
 * tests/test_common.h (the engine's) has start_game, fake_input, run_ticks
 * and saw_event. A new rule gets a test here.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "states/state.h"     /* howto_*: the HOW TO PLAY pages */
#include "render/vecfont.h"   /* vecfont_drawable */

static void test_start(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_PLAYING && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1));
    CHECK(world_hiscore_counts(&w));
}

/* 'ticks' ticks with the stick held at (x, y). (run_ticks in test_common.c
 * lets go of the stick every tick.) */
static void push(World *w, float x, float y, int ticks)
{
    Input in;
    memset(&in, 0, sizeof in);   /* every field zero: no button down */
    in.move_x = x;
    in.move_y = y;
    for (int t = 0; t < ticks; t++) world_update(w, &in, GAME_TICK_DT);
}

/* The player moves the way he is pushed, no faster on a diagonal, and the
 * field's edge stops him. */
static void test_moves(void)
{
    static World w;
    start_game(&w, 2, DIFFICULTY_NORMAL);
    const Vec2 from = w.player.pos;
    push(&w, 1.0f, 0.0f, GAME_TICK_RATE / 2);   /* right, half a second */
    const float moved = w.player.pos.x - from.x;
    CHECK(SDL_fabsf(moved - tune.player_speed * 0.5f) < 1.0f && w.player.pos.y == from.y);

    world_start(&w, &w.setup);
    push(&w, 1.0f, 1.0f, 10);   /* a diagonal push, length 1.41: scaled back to 1 */
    const Vec2 d = vec2_sub(w.player.pos, from);
    CHECK(SDL_fabsf(vec2_length(d) - tune.player_speed * 10.0f * GAME_TICK_DT) < 0.5f);

    push(&w, 1.0f, 1.0f, GAME_TICK_RATE * 10);   /* long enough to reach the corner */
    const float edge = tune.field_margin + tune.player_size * 0.5f;
    CHECK(w.player.pos.x == (float)GAME_WIDTH - edge && w.player.pos.y == (float)GAME_HEIGHT - edge);
}

/* The same seed and the same inputs play the same game; the bot moves. */
static void test_deterministic(void)
{
    static World a, b;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_HARD, .seed = 4242 };
    world_start(&a, &setup);
    world_start(&b, &setup);
    Input ia, ib;
    memset(&ia, 0, sizeof ia);
    memset(&ib, 0, sizeof ib);
    float travelled = 0.0f;
    for (int t = 0; t < GAME_TICK_RATE * 20; t++) {
        demo_bot_input(&a, &ia, (Uint64)t);
        demo_bot_input(&b, &ib, (Uint64)t);
        world_update(&a, &ia, GAME_TICK_DT);
        world_update(&b, &ib, GAME_TICK_DT);
        travelled += vec2_length(vec2_sub(a.player.pos, a.player.prev_pos));
    }
    CHECK(a.player.pos.x == b.player.pos.x && a.player.pos.y == b.player.pos.y);
    CHECK(travelled > 1000.0f);   /* the demo shows something moving */
}

/* A cheat marks the run: it never enters the tables. */
static void test_cheats(void)
{
    static World w;
    start_game(&w, 3, DIFFICULTY_NORMAL);
    world_cheat_set_immortal(&w, true);
    CHECK(w.cheated && w.cheat_immortal && !world_hiscore_counts(&w));
    world_cheat_set_immortal(&w, false);
    CHECK(w.cheated);   /* switching it off doesn't un-cheat the run */
    world_set_speed(&w, 70);
    CHECK(w.speed_percent == 70);
}

static bool drawable(const char *s)
{
    return vecfont_drawable(s);
}

/* Every word the screens print from this game, in the vector font's characters. */
static void test_words(void)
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
    CHECK(drawable(GAME_NAME) && drawable(GAME_TAGLINE));
}

int main(void)
{
    printf("the game's own tests\n");
    test_start();
    test_moves();
    test_deterministic();
    test_cheats();
    test_words();
    return test_finish();
}
