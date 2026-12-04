# Cookbook: what every game has

Part of the guide to making a game on PerDia Arcade Engine: [the contents](../MAKING_A_GAME.md). Recipes for every kind of game,
2D or projected: the lists a game hands the engine (its events, sounds, stats, numbers, actions, settings and
names), the run's rules, the World's contract with the engine, the demo bot and the tests. The starter
([`starter/`](../../starter/)) has each of these in its smallest form; the snippets below
are copied from the example games and checked by `tools/check_docs.py`. The details are in [the rules, the lists and
the numbers](03-rules-and-lists.md), [controls and settings](04-controls-and-settings.md), [the screens and the
HUD](05-screens-and-hud.md) and [testing](08-testing.md). The cookbooks for each kind: [2D](cookbook-2d.md), [3D
projected](cookbook-projected.md).

## I want ... (the table)
| I want | Header or list | Functions, types and macros | Where a game does it |
|---|---|---|---|
| the engine to run my rules | `game/world.h` (the contract) | `world_start`, `world_update`, `world_draw`, `GameSetup`, `WorldPhase` | `orbit/game/world.h` |
| an event of my own | `game/events.def`, `core/events.h` | `GAME_EVENT`, `GameEvent`, `events_push`, `events_clear` | `sample/game/events.def`, `sample/game/world.c` |
| a sound for an event | `game/sounds.def`, `audio/sfx.h` | `GAME_EVENT_SOUND`, `SfxId` | `sample/game/sounds.def` |
| a sound of my own, designed as data | `game/sfx.def`, `audio/sfx.h` | `GAME_SFX`, `GAME_SFX_IMPORTANT` | [rules and lists](03-rules-and-lists.md) |
| a sound that depends on the event | `game/game_info.h` | `GAME_SOUND_FOR_EVENT` | [rules and lists](03-rules-and-lists.md) |
| the interface's sounds from files of my own | `game/game_info.h`, `assets/sfx/<set>/` | `GAME_SFX_SET`, `sfx_name` | [below](#the-interfaces-sounds-a-set-of-your-own) |
| a tuned number | `game/tuning_list.h`, `data/tuning.cfg`, `core/tuning.h` | `TF`, `TI`, `TFA`, `TIA`, `tune.name` | `sample/game/tuning_list.h` |
| a lifetime stat | `game/stats.def`, `systems/stats.h` | `GAME_STAT`, `STAT_ADD`, `STAT_BEST` | `sample/game/stats.def` |
| an achievement | `data/achievements.txt` | `[id]`, `event`, `count`, filters | `sample/data/achievements.txt` |
| score, extra lives and a combo | `systems/run.h` | `run_points`, `run_lives_due`, `run_life_won`, `run_combo_hit`, `run_combo_tick` | `sample/game/world.c`, `rooms/game/world.c` |
| a cheat that marks the run | `systems/run.h` | `run_cheat_switch`, `run_speed_percent` | `orbit/game/world.c` |
| my own actions and keys | `game/actions.def`, `input/input.h` | `GAME_ACTION`, `GAME_AXIS`, `input_down`, `input_pressed`, `input_amount`, `GAME_CONTROLS_VERSION` | `orbit/game/actions.def` |
| my own settings | `game/settings.def`, `systems/save.h` | `GAME_SETTING`, `GAME_APPLY_SETTINGS` | `orbit/game/settings.def`, `orbit/game/world.c` |
| the game's name and save folder | `game/game_info.h` | `GAME_NAME`, `GAME_TAGLINE`, `GAME_WINDOW_NAME`, `GAME_SAVE_ORG`, `GAME_SAVE_APP` | `orbit/game/game_info.h` |
| the screens' nouns | `game/game_info.h`, `core/words.h` | `GAME_WORD_WAVE`, `GAME_WORD_WAVES`, `GAME_WORD_CRAFT` | `orbit/game/game_info.h` |
| the screens' colours | `game/game_info.h`, `ui/theme.h` | `GAME_UI_THEME`, `UiTheme`, `ui_theme_defaults` | [screens and HUD](05-screens-and-hud.md) |
| my own title layout | `game/game_info.h`, `ui/screen_layout.h`, `ui/title_layout.h` | `GAME_SCREEN_LAYOUT` (look at `screen`: `SCREEN_TITLE`), `ScreenLayout`, `ScreenPart`, `screen_layout_part`, `title_layout_left`, `title_layout_low`, `title_layout_poster`, `TITLE_TEXT_TAGLINE`, `TITLE_TEXT_HISCORE` | `orbit/game/title.c`; [screens and HUD](05-screens-and-hud.md), "A screen as a table of parts" |
| a restyled pause or settings screen (or any other screen) | `game/game_info.h`, `ui/screen_layout.h`, `states/screen_tables.h` | `GAME_SCREEN_LAYOUT`, `SCREEN_PAUSE`, `SCREEN_SETTINGS`, `screen_layout_part`, `screen_layout_find`, `screen_layout_remove`, `screen_layout_add`, `screen_layout_move`, `screen_part`, `ScreenWords`, `SCREEN_FACE_REAL`, `SCREEN_ROLE_OWN`, `SCREEN_BACKDROP_CODE`, `HISCORES_PART_TABLE` and the other own kinds | `orbit/game/title.c` (`pause_layout`, `settings_layout`); `labs/game/lab_screen_layout.c` |
| a model or picture of my own on a screen | `game/game_info.h`, `ui/screen_layout.h` | `SCREEN_PART_GAME`, `GAME_SCREEN_DRAW`, `ScreenBox` | `orbit/game/title.c` (`orbit_screen_draw`) |
| a menu of my own on the left, or in the real font | `ui/menu.h` | `Menu.x`, `MenuAlign`, `MenuFace`, `MENU_FACE_REAL` | [screens and HUD](05-screens-and-hud.md) |
| the craft the player chooses (optional: without it, one unnamed craft) | `game/ship.h` | `ShipType`, `SHIP_COUNT`, `ShipDef`, `ship_def`, `ship_unlocked_by`, `ship_draw` | `sample/game/ship.h` |
| HOW TO PLAY | `states/howto.h`, `game/game_info.h` | `HowtoPage`, `game_howto_pages`, `HOWTO_KEYS_OF`, `GAME_HOWTO_PICTURE` | `sample/game/howto_pages.c` |
| pictures with a vector fallback | `game/art.def`, `render/art.h` | `GAME_ART`, `art_get` | `sample/game/art.def` |
| music | `game/music.def` | `GAME_MUSIC`, `GAME_MUSIC_WANTED` | `src/defaults/game/music.def` |
| a text file of my own | `systems/lineparse.h` | `lineparse_init`, `lineparse_next_line`, `lineparse_word`, `lineparse_whole`, `lineparse_decimal` | [rules and lists](03-rules-and-lists.md) |
| a test of the rules | `tests/test_common.h` | `CHECK`, `REQUIRE` (check, then leave the test), `start_game`, `run_ticks`, `saw_event` | `sample/tests/test_sample.c` |
| a Debug scene to look at | `game/game_info.h` | `GAME_DEV_SCENE` | `orbit/game/dev.c`; the starter's `game/dev.c` (`PERDIA_GAME_VIEW`) |
| a journal or logbook kept in the save | `systems/journal.h`, `ui/journal_draw.h` | `journal_add`, `journal_complete`, `journal_list`, `journal_unread`, `journal_encode`, `journal_decode`, `journal_panel_draw`, `journal_view_move` | `labs/game/lab_journal.c` |
| words in a real font, sharp at any size | `render/sdffont.h` | `sdffont_draw`, `SDFFONT_REGULAR`, `SDFFONT_SEMIBOLD`, `SDFFONT_TABULAR`, `sdffont_text_width`, `sdffont_wrap` | [screens and HUD](05-screens-and-hud.md) |
| styled vector words (bold, italic, a gradient, a shadow) | `render/font.h`, `render/vecfont.h` | `FontStyle`, `font_style`, `font_draw_styled`, `VECFONT_DISPLAY`, `VECFONT_READING`, `VECFONT_ROUND` | [screens and HUD](05-screens-and-hud.md) |
| a HUD that is not bloomed, over the finished picture | `render/layer.h` | `renderer_set_layer`, `RENDER_LAYER_UI`, `RENDER_LAYER_SHOW`, `renderer_round_rect` | [screens and HUD](05-screens-and-hud.md) |
| panels, readouts, buttons, sliders, choices and lists | `ui/ui.h` | `Ui`, `ui_init`, `ui_begin`, `ui_end`, `ui_input_from_actions`, `ui_panel_begin`, `ui_value`, `ui_bar`, `ui_note` and `ui_text_at` (a colour by `UiRole`), `ui_button`, `ui_toggle`, `ui_slider`, `ui_stepper`, `ui_choice`, `ui_list`, `UiStyle`, `ui_style_parse`, `assets/styles/round.style` | [screens and HUD](05-screens-and-hud.md); `labs/game/lab_ui.c` |
| a HUD that is shown but takes no input for a while | `ui/ui.h` | `ui_set_enabled`, `ui_enabled` | [screens and HUD](05-screens-and-hud.md), "Shown but not live: a readout" |
| a key prompt that follows the player's bindings | `ui/ui_keys.h`, `input/input.h` | `UiKeyNames`, `ui_key_names_read` (in the update), `ui_prompt_action`, `ui_key_name`, `input_action_keys`, `input_action_buttons` | [screens and HUD](05-screens-and-hud.md), "Key names that follow the bindings" |
| a label pinned to a thing in the world, and picking it | `ui/ui.h`, `render/uiview.h` | `ui_pin`, `ui_pin_button`, `UiView`, `ui_view_project`, `ui_view_ray`, `ui_view_pick_nearest` | [screens and HUD](05-screens-and-hud.md) |
| an options and help screen over the world | `ui/ui_screen.h`, `ui/ui_backdrop.h`, `input/input.h` | `UiScreen`, `UiScreenDesc`, `ui_screen`, `ui_screen_open`, `ui_help`, `ui_backdrop_stars`, `ui_backdrop_dim`, `ui_wants_keys`, `ACTION_MENU_PAGE_PREV` / `_NEXT` (the pages, in the `Input`) | [screens and HUD](05-screens-and-hud.md) |
| a recording with or without the interface | `core/snap.h` | `PERDIA_SNAP_HUD=none\|show\|ui\|all` | [screens and HUD](05-screens-and-hud.md) |

## The World and the engine
The engine calls a handful of functions a game's `game/world.h` declares; ARCHITECTURE.md lists the contract, and the
fields marked `engine` are the ones the engine reads. `world_update` is the rules (no drawing, no sound, no clock);
`world_draw` only reads the World (`const`) and draws it, `alpha` of the way to the next tick.
<!-- from: orbit/game/world.h -->
```c
/* ---- engine: the functions the engine calls ----------------------------------- */

void world_start(World *w, const GameSetup *setup);
void world_update(World *w, const Input *in, float dt);
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);   /* scene_draw.c */
/* The score, for the engine's GAME_SCORE_RUN and GAME_SCORE_BEST hooks
 * (named in game/game_info.h): world_hiscore_counts says whether this run
 * may enter the tables (no cheat, full speed, not the demo);
 * world_score_run fills the run's entry ('entry' is the caller's) and
 * answers the same; world_score_best is handed the table's best, for the HUD. */
bool world_hiscore_counts(const World *w);
bool world_score_run(const World *w, ScoreEntry *entry);
void world_score_best(World *w, int best);
void world_set_speed(World *w, int percent);
float world_music_intensity(const World *w);
void world_apply_autofire(const World *w, Input *in);
void world_cheat_set_infinite_lives(World *w, bool on);
void world_cheat_set_immortal(World *w, bool on);
int  world_cheat_skip_wave(World *w);
void world_cheat_clear_wave(World *w);
```

A game that keeps score names the two score functions as hooks in its `game/game_info.h` (without `GAME_SCORE_RUN` it
has no high-score tables at all); a game with no craft to choose has no `game/ship.h` (the engine's default, one unnamed
craft, takes its place). `world_cheat_skip_wave` answers the wave the game is at now (0: it has none).
<!-- from: orbit/game/game_info.h -->
```c
struct World;
struct ScoreEntry;
bool world_score_run(const struct World *w, struct ScoreEntry *entry);
void world_score_best(struct World *w, int best);
#define GAME_SCORE_RUN  world_score_run
#define GAME_SCORE_BEST world_score_best
```

## An event
A game's own events are one line each in `game/events.def`, an X-macro list the engine includes (so it has no
`#pragma once`). Each says what its `value` means.
<!-- from: orbit/game/events.def -->
```c
GAME_EVENT(FOE_DOWN,        "foe_down")         /* a foe was destroyed; value = its kind (FoeKind: 0 raider, 1 bomber, 2 mine) */
GAME_EVENT(ROCK_BROKEN,     "rock_broken")      /* a rock was shot apart; value = its size (3 big .. 1 small) */
GAME_EVENT(CELL_TAKEN,      "cell_taken")       /* a power cell was picked up; value = cells now carried */
GAME_EVENT(CELLS_DOCKED,    "cells_docked")     /* cells delivered through the dock; value = how many at once */
GAME_EVENT(HULL_SEEDED,     "hull_seeded")      /* a bomber reached the ring and seeded the swarm; value = cells taken */
GAME_EVENT(HULL_SCRUBBED,   "hull_scrubbed")    /* the player shot swarm off the hull; value = cells cleared */
GAME_EVENT(CRATE_TAKEN,     "crate_taken")      /* a weapon crate was picked up; value = the weapon (WeaponId) */
GAME_EVENT(TARGET_LOCKED,   "target_locked")    /* the lock closed on a foe; value = its kind */
GAME_EVENT(SHIELD_HIT,      "shield_hit")       /* the shield took a hit and held; value = shield left, percent */
GAME_EVENT(STATION_LOST,    "station_lost")     /* the swarm took the ring: the game ends */
GAME_EVENT(BOOST_STARTED,   "boost_started")    /* the afterburner lit */
```

The rules emit an event with the snapshot every event carries (wave, lives, score, difficulty...), which achievements and
stats filter on:
<!-- from: sample/game/world.c -->
```c
static void emit(World *w, EventType type, int value, float x)
{
    GameEvent e = {
        .type = type, .value = value, .x = x,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = !w->wave_life_lost, .perfect = w->wave_misses == 0,
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}
```

## A sound for an event
`game/sounds.def` says which sound each of the game's events plays and how loud. The sounds are the engine's
(`audio/sfx.h`) and the game's own (`game/sfx.def`: each designed as numbers, `GAME_SFX(ID, "name", { design })`). An
event with no row is silent.
<!-- from: sample/game/sounds.def -->
```c
GAME_EVENT_SOUND(POD_SHOT, POP, 0.9f)
```

A game's own sound, as the engine's header shows it:
<!-- from: src/audio/sfx.h -->
```c
    /* The GAME's own sounds follow (optional: game/sfx.def). Each line
     *
     *     GAME_SFX(LASER, "laser", { .layer_count = 1, .layers = { { WAVE_SQUARE, 900.0f, 200.0f, ... } } })
     *
     * becomes SFX_LASER here, a name for tools ("laser"), and its design:
     * an SfxDef written out as data (audio/sfx_internal.h says what the
     * numbers are). A line GAME_SFX_IMPORTANT(LASER) marks one that must
     * never be dropped when many sounds play at once. */
```

## The interface's sounds: a set of your own
Every sound starts as the synth's. A game with recorded or generated sounds names their folder in `game/game_info.h`:

```c
#define GAME_SFX_SET "holo"   /* reads assets/sfx/holo/<name>.wav at start-up */
```

Each file is named for its sound with `sfx_name` (`audio/sfx.h`): the screens play `menu_move` (the selection moved, a
value changed), `menu_select` (a row confirmed), `menu_back` (a screen left with BACK, Esc or its BACK row),
`pause_open`, `pause_close` (play goes on), `denied` (not possible now) and `achievement`; the game's events play the
rest, its own sounds by the names in `game/sfx.def`. A sound with no file in the folder keeps the synth's, so a set may
hold one file or all of them. The App loads the set when it starts (with a sound device), as this:
<!-- from: src/core/app.c -->
```c
#ifdef GAME_SFX_SET
        audio_load_sfx_set(&app->audio, 1, GAME_SFX_SET);
        audio_set_sfx_set(&app->audio, 1);
#endif
```
The folder goes beside the program with the game's other assets (`assets/sfx/` is copied by the build). Without the
define nothing changes. `tests/test_sfx.c` (`test_sound_set`) checks a set of one file.

## A tuned number
Every number a designer would change goes in `game/tuning_list.h` (its name, its range, what it means) and
`data/tuning.cfg` (its value); the build bakes the file in and stops if one is missing or out of range. The code reads
`tune.name`. A Debug build re-reads the file with F7.
<!-- from: sample/game/tuning_list.h -->
```c
TSECTION("Game flow and scoring")
TF(wave_intro_time, 0.0f, 7.2f,
   "seconds of WAVE n / GET READY before the wave starts")
TF(combo_window, 0.0f, 10.0f,
   "seconds after shooting a pod in which the next one raises the combo")
TI(combo_max, 1, 99,
   "highest combo multiplier (pod points are multiplied by it)")
TI(wave_clear_bonus, 0, 100000,
   "points for clearing a wave, times the wave number")
TI(extra_life_every, 0, 10000000,
   "an extra life every this many points (0 = never)")
```

<!-- from: sample/data/tuning.cfg -->
```ini
# ---------------- Game flow and scoring ----------------

# seconds of WAVE n / GET READY before the wave starts
wave_intro_time = 1.8

# seconds after shooting a pod in which the next one raises the combo
combo_window = 1.1

# highest combo multiplier (pod points are multiplied by it)
combo_max = 8

# points for clearing a wave, times the wave number
wave_clear_bonus = 100

# an extra life every this many points (0 = never)
extra_life_every = 30000
```

## A lifetime stat
One line in `game/stats.def`: its key in the stats file, its label, whether it adds up or keeps the best, and the event
that changes it.
<!-- from: sample/game/stats.def -->
```c
GAME_STAT(PODS, "pods", "PODS SHOT", STAT_ADD, POD_SHOT, 1)
```

## An achievement
One section in `data/achievements.txt`: a name and a description in the vector font's letters, the event that counts,
how many, and filters. Never rename an id once players have progress.
<!-- from: sample/data/achievements.txt -->
```ini
[first_flight]
name  = FIRST FLIGHT
desc  = START YOUR FIRST GAME
event = game_started

[first_pod]
name  = FIRST POD
desc  = SHOOT A POD
event = pod_shot
icon  = kill
```

## Score, extra lives and a combo
`systems/run.h` has the run's rules every arcade game repeats: points times the difficulty's multiplier, rounded; an
extra life every N points up to a most. They return what changed, so the game emits its own events.
<!-- from: sample/game/world.c -->
```c
static void add_score(World *w, int points, float x)
{
    const int gained = run_points(points, difficulty_profile(w->difficulty)->score_multiplier);
    if (gained <= 0) return;
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained, x);
    for (int due = run_lives_due(w->score, &w->next_extra_life, tune.extra_life_every); due > 0; due--) {
        if (run_life_won(&w->lives, tune.lives_max)) emit(w, EVT_EXTRA_LIFE, 0, x);
    }
}
```

A combo: one more for each quick hit (`run_combo_hit`), back to 1 when too slow (`run_combo_tick`).
<!-- from: rooms/game/world.c -->
```c
static void destroy_enemy(World *w, Enemy *e, bool by_shot)
{
    e->active = false;
    particles_explosion(&w->particles, e->pos, ENEMY_SPARK);
    shake_add(&w->shake, tune.trauma_enemy, 1.0f);
    if (!by_shot) return;
    if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) emit(w, EVT_COMBO_CHANGED, w->combo.level, e->pos.x);
    emit(w, EVT_ENEMY_SHOT, w->combo.level, e->pos.x);
    add_score(w, tune.score_enemy * w->combo.level, e->pos.x);
}
```

## Cheats and slowed runs
A run that was helped never counts for scores or achievements: `run_cheat_switch` sets a cheat and marks the run, and the
World's `world_hiscore_counts` says so to the score hook.
<!-- from: orbit/game/world.c -->
```c
bool world_hiscore_counts(const World *w)
{
    return !w->cheated && !w->demo && w->speed_percent >= 100;
}

bool world_score_run(const World *w, ScoreEntry *entry)
{
    entry->score = w->score;
    entry->wave  = w->wave;
    entry->ship  = (int)w->ship;
    return world_hiscore_counts(w);
}

void world_score_best(World *w, int best)
{
    w->hi_score = best;   /* shown in the HUD, never raised by the rules */
}

void world_set_speed(World *w, int percent)
{
    w->speed_percent = run_speed_percent(w->speed_percent, percent);   /* once slowed, the run stays marked */
}

float world_music_intensity(const World *w)
{
    if (w->phase != PHASE_PLAYING) return 0.3f;
    if (w->lives <= 1 || world_swarm_share(w) > tune.swarm_lose_share * 0.6f) return 1.0f;
    return SDL_min(1.0f, 0.5f + 0.5f * wave_pressure(w->wave, w->difficulty));
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase == PHASE_GAME_OVER) return;   /* there FIRE means "play again": never pressed for you */
    input_autofire(in, ACTION_FIRE, false);   /* held; pressed on the tick it goes down */
}
```

## Actions and keys
`game/actions.def` lists what the player can do: a save name, the controls screen's words, flags, two keys, two pad
buttons and a mouse button; then the axes, each from two actions and a stick. The engine keeps only pause, the menu keys
and the developer keys. When a default changes after players have saves, raise `GAME_CONTROLS_VERSION`.
<!-- from: orbit/game/actions.def -->
```c
/*          id            save name      words              flags                  key 1                key 2                  pad 1                              pad 2                     mouse */
GAME_ACTION(FIRE,         "fire",        "FIRE",            INPUT_ACTION_CONFIRMS, SDL_SCANCODE_LCTRL,  SDL_SCANCODE_UNKNOWN,  SDL_GAMEPAD_BUTTON_WEST,           INPUT_PAD_NONE,           INPUT_MOUSE_LEFT)
GAME_ACTION(THRUST,       "thrust",      "THRUST",          INPUT_ACTION_MOVES,    SDL_SCANCODE_W,      SDL_SCANCODE_UNKNOWN,  INPUT_PAD_RT,                      INPUT_PAD_NONE,           INPUT_MOUSE_NONE)
GAME_ACTION(BRAKE,        "brake",       "BRAKE",           INPUT_ACTION_MOVES,    SDL_SCANCODE_S,      SDL_SCANCODE_UNKNOWN,  INPUT_PAD_LT,                      INPUT_PAD_NONE,           INPUT_MOUSE_NONE)
GAME_ACTION(SLIDE_LEFT,   "slide_left",  "SLIDE LEFT",      INPUT_ACTION_MOVES,    SDL_SCANCODE_A,      SDL_SCANCODE_UNKNOWN,  SDL_GAMEPAD_BUTTON_DPAD_LEFT,      INPUT_PAD_NONE,           INPUT_MOUSE_NONE)
GAME_ACTION(SLIDE_RIGHT,  "slide_right", "SLIDE RIGHT",     INPUT_ACTION_MOVES,    SDL_SCANCODE_D,      SDL_SCANCODE_UNKNOWN,  SDL_GAMEPAD_BUTTON_DPAD_RIGHT,     INPUT_PAD_NONE,           INPUT_MOUSE_NONE)
    ...
/* The axes. The first two are also Input.move_x / move_y: sliding sideways, and thrust (-1) or brake (+1). */
/*        id      negative       positive       stick */
GAME_AXIS(MOVE_X, SLIDE_LEFT,    SLIDE_RIGHT,   INPUT_STICK_LEFT_X)
GAME_AXIS(MOVE_Y, THRUST,        BRAKE,         INPUT_STICK_LEFT_Y)
GAME_AXIS(LOOK_X, TURN_LEFT,     TURN_RIGHT,    INPUT_STICK_RIGHT_X)
GAME_AXIS(LOOK_Y, NOSE_UP,       NOSE_DOWN,     INPUT_STICK_RIGHT_Y)
GAME_AXIS(ROLL,   ROLL_LEFT,     ROLL_RIGHT,    INPUT_STICK_NONE)
```

## A setting of the game's own
`game/settings.def` adds rows to the settings screen (a bar or words for each value), saved as `game_<name>`; the engine
hands the values to the game's `GAME_APPLY_SETTINGS` function after every change and every start of a game.
<!-- from: orbit/game/settings.def -->
```c
/*           id            save name       words           values default  words for each value */
GAME_SETTING(MOUSE_SPEED,  "mouse_speed",  "MOUSE SPEED",  9,     4,       "")
GAME_SETTING(INVERT,       "invert",       "INVERT PITCH", 2,     0,       "OFF|ON")
GAME_SETTING(VIEW,         "view",         "VIEW",         2,     0,       "CHASE|COCKPIT")
GAME_SETTING(AIM_HELP,     "aim_help",     "AIM HELP",     2,     0,       "ON|OFF")
```

<!-- from: orbit/game/world.c -->
```c
void orbit_apply_settings(World *w, const int *values)
{
    /* MOUSE SPEED's bar of 9 steps: 0.4x .. 2.0x, step 4 (the default) is 1x. */
    w->mouse_speed = 0.4f + 0.15f * (float)values[GAME_SETTING_MOUSE_SPEED];
    w->invert_pitch = values[GAME_SETTING_INVERT] == 1;
    w->cockpit = values[GAME_SETTING_VIEW] == 1;
    w->aim_help = values[GAME_SETTING_AIM_HELP] == 0;
}
```

## The game's names and hooks
`game/game_info.h` names the game, its window and its save folder, and the hooks: functions of the game's own that the
engine calls when they are named here. **Every game needs its own `GAME_SAVE_ORG` and `GAME_SAVE_APP`**: two games with
the same names overwrite each other's saves.
<!-- from: orbit/game/game_info.h -->
```c
#define GAME_NAME         "PERDIA ORBIT"                 /* the logo on the title screen (the vector font: printable ASCII) */
#define GAME_TAGLINE      "GUARD THE SPINDLE"          /* the line under it */
#define GAME_WINDOW_NAME  "PerDia Orbit"                 /* the window's title */
#define GAME_SAVE_ORG     "perdia"                    /* SDL pref path: the folder of the maker ...  */
#define GAME_SAVE_APP     "perdia-orbit"                 /* ... and the game: ~/.local/share/perdia/perdia-orbit/ */
#define GAME_WORD_CRAFT   "FIGHTER"                    /* the engine's screens: what the player chooses */

/* While a game is played the engine captures the pointer, and the mouse's
 * motion (Input.mouse_dx / mouse_dy) turns the fighter. */
#define GAME_MOUSE_LOOK   1
```

## The craft the player chooses
`game/ship.h` gives the engine the craft (a ship, a fighter, an engine: `GAME_WORD_CRAFT` names them): how many, a table of
`ShipDef`s, which event opens each, and how to draw one on the launch screen. A game with nothing to choose leaves it out.
<!-- from: sample/game/ship.h -->
```c
typedef enum ShipType {
    SHIP_BALANCED,   /* "THE ARROW" */
    SHIP_FAST,       /* "THE DART" */
    SHIP_HEAVY,      /* "THE WEDGE" */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;         /* "THE DART" */
    const char *about;        /* one line for the launch screen */
    const char *unlock_text;  /* how to earn it ("" for the one that is always open) */
    ArtId       art;          /* its sprite */
    Color       color;        /* its neon colour (the vector hull, its name) */
    /* Filled in from the tuning file every time the row is read: */
    float speed;              /* x the plain speed */
    float shot_speed;         /* x the shot's speed (below 1: each shot is in flight longer) */
    float hit_radius;         /* x how near a pod must come to destroy it */
    float draw_scale;         /* x its drawn size */
    int   extra_shots;        /* shots that may be in flight at once, on top of tune.player_shots */
} ShipDef;
```

## HOW TO PLAY
The screen is the engine's; the pages are the game's, a `static const` table returned by `game_howto_pages`.
<!-- from: sample/game/howto_pages.c -->
```c
const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
```

A row whose `icon` is `HOWTO_KEYS_OF(ACTION_X)` is a KEYS row (engine 0.30): it prints the keys bound to that
action now, after any rebinding on the controls screen, with its name (if not `""`) in front. The key column is as wide
as the page's widest key words.
<!-- from: sample/game/howto_pages.c -->
```c
        { HOWTO_KEYS_OF(ACTION_FIRE), WHITE, GOLD, false, "HOLD", "FIRE" },   /* "HOLD LEFT CTRL OR Z", as bound now */
        { HOWTO_KEYS_OF(ACTION_MENU), WHITE, GOLD, false, "", "PAUSE" },
```
A row's picture, while its image is not loaded, is the game's to draw: name a function as `GAME_HOWTO_PICTURE` in
`game/game_info.h` and draw the thing's vector shape there (true: drawn; false: the screen's dot).
<!-- from: sample/game/howto_pages.c -->
```c
bool sample_howto_picture(Renderer *r, const HowtoRow *row, float x, float y, float size, float time)
{
    const Vec2 c = vec2(x, y);
    if (row->icon == ART_SHIP_A) {
        ship_draw(r, NULL, SHIP_BALANCED, c, size * 0.8f, 0.0f, 1.0f);   /* NULL art: the vector hull */
        return true;
    }
    if (row->icon == ART_POD) {
        /* The pod's diamond, as world_draw.c draws it, pulsing gently. */
        const float half = size * 0.4f, pulse = 0.85f + 0.15f * SDL_sinf(time * 5.0f);
        const Vec2 shape[4] = { { 0, -half }, { half * 0.8f, 0 }, { 0, half }, { -half * 0.8f, 0 } };
        neon_poly(r, shape, 4, c, 3.0f, color_scale(row->color, pulse));
        return true;
    }
    return false;
}
```

## Pictures with a vector fallback
`game/art.def` lists the images a game may have; every one is optional. Until its file exists, `art_get` returns NULL and
the thing is drawn as its vector shape ([2D cookbook](cookbook-2d.md), "Drawing with neon lines").
<!-- from: sample/game/art.def -->
```c
GAME_ART(SHIP_A, "assets/sprites/ship_a.png")   /* the three craft (game/ship.h) */
GAME_ART(SHIP_B, "assets/sprites/ship_b.png")
GAME_ART(SHIP_C, "assets/sprites/ship_c.png")
GAME_ART(POD,    "assets/sprites/pod.png")      /* the drifting target */
```

## Music
`game/music.def` lists the tracks (`GAME_MUSIC(ID, "stem")`); a game without it gets the engine's default, one track for
play. `GAME_MUSIC_WANTED` chooses which plays.
<!-- from: src/defaults/game/music.def -->
```c
GAME_MUSIC(GAME, "game")
```

## A text file of the game's own
`systems/lineparse.h` is the pieces of a reader: lines without comments, words, comma items, whole and decimal numbers,
keywords, the first mistake with its line number.
<!-- from: src/systems/lineparse.h -->
```c
/* Copies the next line of the text at '*at' into 'line' ('size' bytes,
 * '\0'-ended), without its '#' comment and its newline (a '\r' stays: words
 * are cut at it), moves '*at' past it and counts it in lp->line. A '#'
 * inside "double quotes" is text, not a comment (inside them a backslash
 * keeps the next character, so \" does not end them). '*too_long'
 * (out) says whether characters were dropped because the line did not fit.
 * False at the end of the text (nothing read). */
bool lineparse_next_line(LineParse *lp, const char **at, char *line, size_t size, bool *too_long);
    ...
/* The next word of '*rest' (spaces, tabs and '\r' between words), cut off
 * with a '\0', or NULL at the end (also when '*rest' is NULL). '*rest' moves
 * on past it: a pointer to a pointer, so this function can move the
 * caller's pointer. The word points into the caller's line. */
char *lineparse_word(char **rest);
    ...
/* The next comma-separated item of '*rest', cut off in place, or NULL at the
 * end (also for an empty rest). After the last item '*rest' is NULL. */
char *lineparse_item(char **rest);
    ...
/* A whole number filling all of 'text', -100000 .. 100000, into '*out'.
 * False (and '*out' untouched) for anything else. */
bool lineparse_whole(const char *text, int *out);
    ...
/* A decimal number filling all of 'text', -1e6 .. 1e6, not NaN, into
 * '*out'. False (and '*out' untouched) for anything else. */
bool lineparse_decimal(const char *text, float *out);
    ...
/* The index of 'word' in the 'count' strings of 'keys' (an array of
 * pointers to constant strings, usually a static const table), or -1. The
 * match is exact: case counts. */
int lineparse_key(const char *word, const char *const *keys, int count);
```

## A test of the rules
A game's test plays its World headless: start a game, fill an `Input` by hand (or from the demo bot), run ticks, check
the state and the events. A World is big, so tests keep it `static`. The same seed and inputs must give the same game:
<!-- from: sample/tests/test_sample.c -->
```c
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
```

## A Debug scene to look at
A Debug build's `GAME_DEV_SCENE` hook lets an environment variable put the game somewhere worth a snapshot; it marks the
run cheated. Run with `PERDIA_SCENE=play PERDIA_SNAP=<dir>/shot PERDIA_SNAP_AT=4,12` and the variable ([testing](08-testing.md)).
<!-- from: orbit/game/dev.c -->
```c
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
```

## A journal kept in the save
`systems/journal.h` is a journal (a logbook) of up to 64 entries: a category of the game's own (OBJECTIVES, STORY,
PEOPLE; DISCOVERIES), a short key that adds each entry once (a rule may say "add this" every time it runs), a title, a
few sentences, a time stamp in the game's own clock, read and done marks. `journal_add`, `journal_revise`,
`journal_complete`, `journal_mark_read`; `journal_list` gives a category newest first and `journal_unread` its badge.
When full it refuses or drops the oldest (`journal_init`'s choice). It lives in the World (plain data, no pointers);
`journal_encode` appends it to a save as `key = value` lines under a prefix of the game's choosing (any character
survives, long texts go in pieces) and `journal_decode` reads it back from the whole save text, skipping other lines; a
game that reads its save with `kv_parse` hands each line to `journal_decode_kv` instead, then calls
`journal_decode_end`. The file itself is the game's (`kv_write_file`, `kv_pref_path`). `ui/journal_draw.h` draws it: a
panel of tabs (a `JournalTab` names a category), the list with unread dots and done entries struck through, and the
chosen entry's words; a `JournalView` the game keeps is the reader's place, moved by `journal_view_move`. The JOURNAL
lab shows both, and its ALT does the round trip:
<!-- from: labs/game/lab_journal.c -->
```c
    s->fits = journal_encode(&s->journal, PREFIX, text, sizeof text, &used);
    journal_decode(&s->copy, PREFIX, s->fits ? text : "", JOURNAL_FULL_DROP_OLDEST);
    s->match = s->fits && journal_equal(&s->journal, &s->copy);
```
