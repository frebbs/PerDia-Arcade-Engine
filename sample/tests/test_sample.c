/* =============================================================================
 * tests/test_sample.c: the sample game's rules, run headless
 *
 * The World needs only an Input struct (filled in by hand) and a fixed dt,
 * so these tests play whole games in milliseconds: no window, no GPU.
 * 'static World' everywhere: a World is big (the particle pool, the event
 * queue), so it lives in the program's static memory, not on the stack.
 * ============================================================================= */

#include "test_common.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/demo_bot.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "systems/achievements.h"
#include "systems/stats.h"
#include "core/paths.h"
#include "render/vecfont.h"   /* vecfont_drawable */

/* Runs the intro out, so the game is in PHASE_PLAYING. */
static void to_playing(World *w, Input *in)
{
    run_ticks(w, in, (int)(tune.wave_intro_time * (float)GAME_TICK_RATE) + 2);
}

/* An empty field with ONE pod standing still at (x, y): no sway, no speed.
 * One more pod is "still to come", a long time from now, so shooting this
 * one doesn't end the wave. (tune.pod_sway is put back by tuning_reset.) */
static void one_pod(World *w, float x, float y)
{
    tune.pod_sway = 0.0f;
    for (int i = 0; i < POD_MAX; i++) w->pods[i].active = false;
    w->pods_to_spawn = 1;
    w->spawn_timer = 1000.0f;
    w->pods[0] = (Pod){ .active = true, .pos = { x, y }, .prev_pos = { x, y }, .home_x = x };
}

static void test_start(void)
{
    static World w;
    start_game(&w, 1, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.score == 0 && w.lives == NORMAL_LIVES);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_WAVE_STARTED, -1));
    CHECK(w.player.alive && world_pods_alive(&w) == 0 && world_hiscore_counts(&w));
    Input in;
    memset(&in, 0, sizeof in);
    to_playing(&w, &in);
    CHECK(w.phase == PHASE_PLAYING);
    run_ticks(&w, &in, GAME_TICK_RATE * 2);
    CHECK(world_pods_alive(&w) > 0);   /* the wave's pods are arriving */
    CHECK(world_wave_pods(1) == tune.pod_count_base && world_wave_pods(2) > world_wave_pods(1));
    CHECK(world_wave_pods(9999) <= POD_MAX);
}

/* The same seed and the same inputs play the same game. */
static void test_deterministic(void)
{
    static World a, b;
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_HARD, .seed = 4242 };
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
    CHECK(a.score == b.score && a.wave == b.wave && a.lives == b.lives);
    CHECK(a.player.pos.x == b.player.pos.x && world_pods_alive(&a) == world_pods_alive(&b));
    CHECK(a.score > 0);   /* the bot does shoot pods */
}

/* CLASSIC brings the same waves whatever the seed; ENDLESS follows the seed. */
static void test_modes(void)
{
    static World a, b;
    Input in;
    memset(&in, 0, sizeof in);
    for (int mode = MODE_CLASSIC; mode <= MODE_ENDLESS; mode++) {
        GameSetup sa = { .mode = (GameMode)mode, .difficulty = DIFFICULTY_NORMAL, .seed = 1 };
        GameSetup sb = sa;
        sb.seed = 2;
        world_start(&a, &sa);
        world_start(&b, &sb);
        to_playing(&a, &in);
        to_playing(&b, &in);
        CHECK(a.pods[0].active && b.pods[0].active);
        CHECK((a.pods[0].home_x == b.pods[0].home_x) == (mode == MODE_CLASSIC));
    }
    CHECK(game_mode_daily_seed(20261128) != game_mode_daily_seed(20261129));
    CHECK(game_mode_daily_seed(20261128) == game_mode_daily_seed(20261128));
}

static void test_shooting(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 7, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    one_pod(&w, w.player.pos.x, w.player.pos.y - 300.0f);
    bool shot = false, fired = false;
    for (int t = 0; t < GAME_TICK_RATE && !shot; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        fired = fired || saw_event(&w, EVT_SHOT_FIRED, -1);
        shot = saw_event(&w, EVT_POD_SHOT, 1);   /* value: the combo, 1 for a first hit */
    }
    CHECK(fired && shot && world_pods_alive(&w) == 0);
    CHECK(w.score == tune.score_pod);            /* Normal: x1 */
    /* A second pod straight after: the combo goes to 2 and it scores double. */
    one_pod(&w, w.player.pos.x, w.player.pos.y - 300.0f);
    shot = false;
    for (int t = 0; t < GAME_TICK_RATE / 2 && !shot; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        shot = saw_event(&w, EVT_POD_SHOT, 2);
    }
    CHECK(shot && w.combo.level == 2 && w.score == tune.score_pod * 3);
    /* A shot with nothing in its way is a miss, and the wave is no longer "perfect". */
    for (int i = 0; i < SHOT_MAX; i++) w.shots[i].active = false;
    w.pods_to_spawn = 5;                         /* (so the empty field doesn't end the wave) */
    w.spawn_timer = 1000.0f;
    bool missed = false;
    for (int t = 0; t < GAME_TICK_RATE * 2 && !missed; t++) {
        fake_input(&in, t == 0, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        missed = saw_event(&w, EVT_SHOT_MISSED, -1);
    }
    CHECK(missed && w.wave_misses == 1);
    /* Never more shots in flight than the craft allows. */
    for (int t = 0; t < 30; t++) {
        fake_input(&in, true, 0.0f);
        world_update(&w, &in, GAME_TICK_DT);
        int flying = 0;
        for (int i = 0; i < SHOT_MAX; i++) flying += w.shots[i].active;
        CHECK(flying <= world_shot_limit(&w));
    }
    tuning_reset(&tune);
}

static void test_lives(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 9, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    w.pods_to_spawn = 3;                          /* more to come, later: the wave stays open */
    w.spawn_timer = 1000.0f;
    const int dead_ticks = (int)(tune.player_dead_time * (float)GAME_TICK_RATE) + 2;

    /* Immortal (a dev cheat): the pod does nothing, and the run is marked. */
    world_cheat_set_immortal(&w, true);
    w.pods[0] = (Pod){ .active = true, .pos = w.player.pos, .prev_pos = w.player.pos, .home_x = w.player.pos.x };
    run_ticks(&w, &in, 1);
    CHECK(w.player.alive && w.cheated && !world_hiscore_counts(&w));
    world_cheat_set_immortal(&w, false);
    CHECK(w.cheated);                             /* once cheated, always cheated */

    /* A pod on the ship: a life is lost, the pod goes too, the ship comes back invulnerable. */
    tune.pod_sway = 0.0f;
    run_ticks(&w, &in, 1);
    CHECK(!w.player.alive && w.lives == NORMAL_LIVES - 1 && saw_event(&w, EVT_PLAYER_HIT, -1));
    CHECK(world_pods_alive(&w) == 0 && w.wave_life_lost);
    run_ticks(&w, &in, dead_ticks);
    CHECK(w.player.alive && w.player.invuln > 0.0f && w.phase == PHASE_PLAYING);

    /* The last life: game over, then FIRE (after a moment) plays again. */
    w.lives = 1;
    w.player.invuln = 0.0f;
    w.pods[0] = (Pod){ .active = true, .pos = w.player.pos, .prev_pos = w.player.pos, .home_x = w.player.pos.x };
    run_ticks(&w, &in, dead_ticks + 1);
    CHECK(w.phase == PHASE_GAME_OVER && w.lives == 0);
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_GAME_OVER);            /* too soon: a held FIRE can't skip the screen */
    run_ticks(&w, &in, (int)(tune.game_over_input_delay * (float)GAME_TICK_RATE) + 2);
    w.hi_score = 1234;
    fake_input(&in, true, 0.0f);
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.phase == PHASE_WAVE_INTRO && w.wave == 1 && w.lives == NORMAL_LIVES && w.hi_score == 1234);
    tuning_reset(&tune);
}

static void test_waves_and_cheats(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 11, DIFFICULTY_NORMAL);
    to_playing(&w, &in);
    run_ticks(&w, &in, GAME_TICK_RATE);
    world_cheat_clear_wave(&w);
    CHECK(w.cheated && world_pods_alive(&w) == 0);
    run_ticks(&w, &in, 1);
    CHECK(w.phase == PHASE_WAVE_CLEAR && saw_event(&w, EVT_WAVE_CLEARED, -1));
    CHECK(w.events.items[0].cheated);             /* a cheated run's events say so: nothing counts them */
    CHECK(w.score == tune.wave_clear_bonus);      /* wave 1's bonus */
    run_ticks(&w, &in, (int)(tune.wave_clear_time * (float)GAME_TICK_RATE) + 2);
    CHECK(w.wave == 2 && w.phase == PHASE_WAVE_INTRO);
    world_cheat_skip_wave(&w);
    CHECK(w.wave == 3 && saw_event(&w, EVT_WAVE_STARTED, -1));

    /* The speed setting marks a run for good; auto-fire never presses FIRE on game over. */
    start_game(&w, 12, DIFFICULTY_NORMAL);
    world_set_speed(&w, 85);
    world_set_speed(&w, 100);
    CHECK(w.speed_percent == 85 && !world_hiscore_counts(&w));
    memset(&in, 0, sizeof in);
    world_apply_autofire(&w, &in);
    CHECK(in.down[ACTION_FIRE] && in.pressed[ACTION_FIRE]);
    w.phase = PHASE_GAME_OVER;
    memset(&in, 0, sizeof in);
    world_apply_autofire(&w, &in);
    CHECK(!in.down[ACTION_FIRE]);
    CHECK(world_music_intensity(&w) >= 0.0f && world_music_intensity(&w) <= 1.0f);
}

/* The craft are earned by events, never by a cheated game. */
static void test_ship_unlocks(void)
{
    GameEvent e = { .type = EVT_WAVE_STARTED, .wave = tune.ship_unlock_wave };
    CHECK(ship_unlocked_by(SHIP_FAST, &e) && !ship_unlocked_by(SHIP_HEAVY, &e) && !ship_unlocked_by(SHIP_BALANCED, &e));
    e.wave--;
    CHECK(!ship_unlocked_by(SHIP_FAST, &e));
    e = (GameEvent){ .type = EVT_COMBO_CHANGED, .value = tune.combo_max };
    CHECK(ship_unlocked_by(SHIP_HEAVY, &e));
    e.cheated = true;
    CHECK(!ship_unlocked_by(SHIP_HEAVY, &e));
    /* The Dart's unlock text names the wave: it must be the tuned one. */
    char wave[16];
    SDL_snprintf(wave, sizeof wave, "WAVE %d ", tune.ship_unlock_wave);
    CHECK(SDL_strstr(ship_def(SHIP_FAST)->unlock_text, wave) != NULL);
    static World w;
    GameSetup setup = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 1, .ship = SHIP_HEAVY };
    world_start(&w, &setup);
    CHECK(world_shot_limit(&w) == tune.player_shots + tune.ship_extra_shots[SHIP_HEAVY]);
}

/* A game played by the bot, with the shipped achievements and the stats
 * listening on a real bus: the starters unlock, every unlock is reported
 * once, and the stats agree with what happened. */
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
    GameSetup setup = { .mode = MODE_ENDLESS, .difficulty = DIFFICULTY_NORMAL, .seed = 2027 };
    world_start(&w, &setup);
    event_bus_dispatch(&bus, &w.events);
    int popped = 0, pods = 0;
    for (int t = 0; t < GAME_TICK_RATE * 90; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        event_bus_dispatch(&bus, &w.events);
        for (int i = 0; i < w.events.count; i++) pods += w.events.items[i].type == EVT_POD_SHOT;
        while (achievements_pop_unlocked(&a) >= 0) popped++;
    }
    CHECK(achievements_find(&a, "first_flight") == 0 && a.unlocked[0]);
    int first_pod = achievements_find(&a, "first_pod"), hard = achievements_find(&a, "the_hard_way");
    CHECK(first_pod >= 0 && a.unlocked[first_pod]);
    CHECK(hard >= 0 && !a.unlocked[hard]);        /* this was Normal */
    CHECK(popped == achievements_unlocked_count(&a));
    CHECK(pods > 0 && stats.value[STAT_PODS] == pods && stats.value[STAT_GAMES] >= 1);
    CHECK(w.events.dropped == 0);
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
    /* The controls page's FIRE row prints the keys bound now (a KEYS row,
     * engine 0.30): the defaults, then a rebinding; every key column's
     * words can be drawn. */
    Input in;
    input_init(&in);
    char words[64];
    Action fire = ACTION_COUNT;
    CHECK(howto_keys_action(0, 1, &fire) && fire == ACTION_FIRE && !howto_has_icon(0, 1));
    CHECK(SDL_strcmp(howto_key_words(&in, 0, 1, words, sizeof words), "HOLD LEFT CTRL OR Z") == 0);
    const float before = howto_key_column(&in, 0);
    CHECK(input_bind_key(&in, ACTION_FIRE, 0, SDL_SCANCODE_F) && input_bind_key(&in, ACTION_FIRE, 1, SDL_SCANCODE_UNKNOWN));
    CHECK(SDL_strcmp(howto_key_words(&in, 0, 1, words, sizeof words), "HOLD F") == 0);
    CHECK(howto_key_column(&in, 0) > 0.0f && howto_key_column(&in, 0) <= before);
    for (int p = 0; p < howto_page_count(); p++) {
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_key_words(&in, p, l, words, sizeof words)));
    }
    input_shutdown(&in);
    for (int m = 0; m < MODE_COUNT; m++) CHECK(drawable(game_mode_name((GameMode)m)) && drawable(game_mode_about((GameMode)m)));
    for (int s = 0; s < SHIP_COUNT; s++) {
        const ShipDef *d = ship_def((ShipType)s);
        CHECK(drawable(d->name) && drawable(d->about) && drawable(d->unlock_text));
    }
}

int main(void)
{
    printf("test_sample\n");
    test_start();
    test_deterministic();
    test_modes();
    test_shooting();
    test_lives();
    test_waves_and_cheats();
    test_ship_unlocks();
    test_bot_session();
    test_words();
    return test_finish();
}
