/* =============================================================================
 * game/world.h: one play session of this game (all the state of a game in
 * progress)
 *
 * A blank start: the player is one shape that moves round an empty field the
 * size of the screen. Nothing else happens yet; DESIGN.md says what will.
 *
 * The World is plain data plus the rules that change it (world.c). It never
 * draws during an update and never touches the window, so the tests can run
 * whole games headless, fast and repeatably (same seed + same inputs = same
 * game). Drawing is world_draw.c, which only reads it.
 *
 * THE CONTRACT WITH THE ENGINE. The engine's screens (src/states) and the
 * App (src/core/app.c) use only what is marked "engine" below. Everything else
 * is this game's own business. ARCHITECTURE.md has the whole contract.
 *
 * Ownership: the World holds no pointers it owns. Everything is embedded
 * (fixed-size fields, no malloc), so a World can be copied, reset with
 * world_start, or thrown away without any clean-up.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/difficulty.h"
#include "core/events.h"
#include "core/game_mode.h"
#include "systems/scores.h"   /* ScoreEntry: the run's entry for the tables */
#include "core/math.h"
#include "core/rng.h"
#include "input/input.h"
#include "render/art.h"
#include "render/renderer.h"
#include "game/ship.h"

/* engine: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). This game never ends
 * yet: it stays in PHASE_PLAYING. */
typedef enum WorldPhase {
    PHASE_PLAYING,
    PHASE_GAME_OVER,
} WorldPhase;

/* engine: everything needed to start a game. Filled in by the App (or a test). */
typedef struct GameSetup {
    GameMode   mode;
    Difficulty difficulty;
    Uint64     seed;            /* the same seed always plays the same game */
    bool       infinite_lives;  /* dev cheat: the run is marked cheated */
    bool       demo;            /* attract mode: nothing counts */
    int        speed_percent;   /* the game speed setting (100 / 85 / 70); 0 = 100 */
    ShipType   ship;            /* the craft chosen on the launch screen (game/ship.h) */
    bool       cheat_ship;      /* that craft is only open thanks to the dev cheat */
} GameSetup;

typedef struct Player {
    Vec2 pos, prev_pos;   /* prev_pos: where it was last tick (for smooth drawing) */
} Player;

typedef struct World {
    GameSetup  setup;           /* engine: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* engine */
    Difficulty difficulty;      /* engine */
    ShipType   ship;            /* the score's entry (GAME_SCORE_RUN: world_score_run) */
    Uint64     seed;
    Rng        rng;             /* the rules' randomness (seeded from 'seed') */

    WorldPhase phase;           /* engine */
    float      phase_time;      /* engine: seconds in the current phase */
    float      time;            /* seconds since the game started (for animation) */

    int        wave;            /* the score's entry (GAME_SCORE_RUN: world_score_run) */
    int        score;           /* the score's entry (GAME_SCORE_RUN: world_score_run) */
    int        lives;           /* lives left */
    int        hi_score;        /* the table's best, shown in the HUD (GAME_SCORE_BEST: world_score_best) */

    bool       cheated;         /* engine: a dev cheat was used: nothing counts */
    bool       cheat_immortal;  /* engine: nothing can hurt the player (dev cheat) */
    bool       demo;            /* engine */
    int        speed_percent;   /* engine: < 100: a slowed game, no hi-score (accessibility) */
    float      shake_strength;  /* engine: 0..1 from the settings (accessibility) */

    Player     player;
    EventQueue events;          /* engine: this tick's events; the App dispatches them */
} World;

/* ---- engine: the functions the engine calls -------------------------------- */

/* Starts a fresh game. Emits EVT_GAME_STARTED. 'setup' is only read (and
 * copied): it may even point at w->setup itself. */
void world_start(World *w, const GameSetup *setup);

/* One fixed tick (dt is always GAME_TICK_DT). The events queue is cleared
 * at the start of every update, so it holds only this tick's events. */
void world_update(World *w, const Input *in, float dt);

/* Draws the field and the HUD (world_draw.c). 'alpha' (0..1) interpolates
 * between the last two ticks. 'art' may be NULL (vector shapes only). */
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);

/* The player's shape at 'pos', 'scale' times its tuned size, 'lit' its
 * brightness (1 = normal): in play, and on the launch screen (game/ship.c). */
void player_draw(Renderer *r, Vec2 pos, float scale, float lit);

/* The score, for the engine's GAME_SCORE_RUN and GAME_SCORE_BEST hooks
 * (named in game/game_info.h): world_hiscore_counts says whether this run
 * may enter the tables (no cheat, full speed, not the demo);
 * world_score_run fills the run's entry ('entry' is the caller's) and
 * answers the same; world_score_best is handed the table's best, for the HUD. */
bool world_hiscore_counts(const World *w);
bool world_score_run(const World *w, ScoreEntry *entry);
void world_score_best(World *w, int best);

/* The accessibility game speed (100 / 85 / 70 %): below 100 marks the run. */
void world_set_speed(World *w, int percent);

/* How intense the adaptive music should be, 0 (calm) .. 1 (full). */
float world_music_intensity(const World *w);

/* Auto-fire (accessibility): holds FIRE in the given input copy. */
void world_apply_autofire(const World *w, Input *in);

/* Dev cheats (Debug builds bind keys to them; the tests call them directly).
 * Each marks the run cheated: it never enters the tables or counts for
 * achievements. With no waves yet, skipping or clearing one only marks it. */
void world_cheat_set_immortal(World *w, bool on);
int  world_cheat_skip_wave(World *w);
void world_cheat_clear_wave(World *w);
