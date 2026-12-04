/* =============================================================================
 * game/world.h: one play session of the SAMPLE GAME (all the state of a game
 * in progress)
 *
 * The sample game is the smallest thing that uses every part of the engine: a
 * ship that moves and shoots, PODS that drift down the screen, waves, lives,
 * a combo, events. A new game starts as a copy of this folder.
 *
 * The World is plain data plus the rules that change it. It never draws
 * during an update and never touches the window, so the tests can run whole
 * games headless, fast and repeatably (same seed + same inputs = same game).
 *
 * THE CONTRACT WITH THE ENGINE. The engine's screens (src/states) and the App
 * (src/core/app.c) use only what is marked "engine" below: the functions
 * world_start / world_update / world_draw / world_set_speed /
 * world_music_intensity / world_apply_autofire and three of the cheats
 * (world_cheat_set_immortal, world_cheat_skip_wave, world_cheat_clear_wave),
 * and the fields setup, mode, difficulty, phase, phase_time, cheated,
 * shake_strength, events and cheat_immortal. The score is the game's own:
 * the engine asks for it through the two hooks game/game_info.h names
 * (world_score_run, world_score_best). Everything else is the game's own
 * business and may look however the game likes.
 *
 * Ownership: the World holds no pointers it owns. Everything is embedded
 * (fixed-size arrays with 'active' flags instead of malloc), so a World can
 * be copied, reset with world_start, or thrown away without any clean-up.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/events.h"
#include "render/shake.h"
#include "systems/run.h"
#include "core/math.h"
#include "core/rng.h"
#include "input/input.h"
#include "render/particle.h"
#include "render/renderer.h"
#include "render/art.h"
#include "core/difficulty.h"
#include "core/game_mode.h"
#include "systems/scores.h"   /* ScoreEntry: the run's entry for the tables */
#include "game/ship.h"

/* engine: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). */
typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "WAVE n / GET READY": the ship can move and fire, no pods yet */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* every pod gone: a short breath before the next wave */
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
    ShipType   ship;            /* the craft flown (game/ship.h); 0 = the balanced one */
    bool       cheat_ship;      /* that craft is only open thanks to the dev cheat: the run is marked cheated */
} GameSetup;

/* The pools' sizes. 'enum' constants (not #define) so the debugger knows their names. */
enum { SHOT_MAX = 8, POD_MAX = 48 };

typedef struct Shot {
    Vec2 pos, prev_pos;    /* prev_pos: where it was last tick (for smooth drawing) */
    bool active;
} Shot;

/* A pod: the sample game's one enemy. It sinks at its own speed, swaying
 * left and right round 'home_x'; one that leaves the bottom comes back at
 * the top. One shot destroys it; touching the ship costs a life. */
typedef struct Pod {
    Vec2  pos, prev_pos;
    float home_x;          /* the middle of its sway */
    float sway_phase;      /* radians: where in the sway it started */
    float speed;           /* units per second, downwards */
    bool  active;
} Pod;

typedef struct Player {
    Vec2  pos, prev_pos;
    bool  alive;
    float invuln;          /* seconds of invulnerability left (after a respawn) */
    float dead_time;       /* seconds since it was destroyed (while !alive) */
    float fire_cooldown;   /* seconds until the next shot may leave */
    float tilt;            /* -1..1: leaning into its sideways movement (drawing only) */
} Player;

typedef struct World {
    GameSetup  setup;           /* engine: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* engine */
    Difficulty difficulty;      /* engine */
    ShipType   ship;            /* the craft flown (the score's entry: GAME_SCORE_RUN, world_score_run) */
    Uint64     seed;
    Rng        rng;             /* the rules' randomness (seeded from 'seed') */

    WorldPhase phase;           /* engine */
    float      phase_time;      /* engine: seconds in the current phase */
    float      time;            /* seconds since the game started (for animation) */

    int        wave;            /* the score's entry (GAME_SCORE_RUN: world_score_run) */
    int        score;           /* the score's entry (GAME_SCORE_RUN: world_score_run) */
    int        lives;           /* lives left */
    int        hi_score;        /* the table's best, shown in the HUD (GAME_SCORE_BEST: world_score_best) */
    int        next_extra_life; /* the score that earns the next life */
    bool       wave_life_lost;  /* a life was lost this wave (the "flawless" flag) */
    int        wave_misses;     /* shots that hit nothing this wave (the "perfect" flag) */
    RunCombo   combo;           /* the multiplier for pod points (.level: 1, or more after quick hits; .time: seconds left for the next) */

    bool       cheated;              /* engine: a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* engine: nothing can destroy the ship (dev cheat) */
    bool       demo;                 /* engine */
    int        speed_percent;        /* engine: < 100: a slowed game, no hi-score (accessibility) */
    float      shake_strength;       /* engine: 0..1 from the settings (accessibility) */
    Shake      shake;                /* screen shake: its trauma, 0..1, decaying (render/shake.h) */

    Player     player;
    Shot       shots[SHOT_MAX];
    Pod        pods[POD_MAX];
    int        pods_to_spawn;   /* pods of this wave that have not arrived yet */
    float      spawn_timer;     /* seconds until the next one arrives */

    ParticleSystem particles;   /* effects only: never read by the rules */
    EventQueue     events;      /* engine: this tick's events; the App dispatches them */
} World;

/* ---- engine: the functions the engine calls ----------------------------------- */

/* Starts a fresh game at wave 1's intro. Emits EVT_GAME_STARTED and
 * EVT_WAVE_STARTED. 'setup' is only read (and copied): it may even point at
 * w->setup itself. */
void world_start(World *w, const GameSetup *setup);

/* One fixed tick (dt is always GAME_TICK_DT). The events queue is cleared
 * at the start of every update, so it holds only this tick's events. */
void world_update(World *w, const Input *in, float dt);

/* Draws the field and the HUD (world_draw.c). 'alpha' (0..1) interpolates
 * between the last two ticks. 'art' may be NULL (vector shapes only). */
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);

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
 * achievements. The engine calls the last three. It never calls
 * world_cheat_set_infinite_lives: when it wants a run with infinite lives
 * (the benchmark) it sets GameSetup.infinite_lives before world_start. */
void world_cheat_set_infinite_lives(World *w, bool on);   /* a lost ship costs no life */
void world_cheat_set_immortal(World *w, bool on);   /* nothing can destroy the ship */
int  world_cheat_skip_wave(World *w);               /* straight to the next wave's intro */
void world_cheat_clear_wave(World *w);              /* every pod gone: the wave ends */

/* ---- the game's own (the HUD, the demo bot and the tests use these) ------ */

/* How many pods wave 'wave' brings. */
int world_wave_pods(int wave);

/* How many pods are on the field now. */
int world_pods_alive(const World *w);

/* How many shots the craft flown may have in flight at once. */
int world_shot_limit(const World *w);
