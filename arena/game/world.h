/* =============================================================================
 * game/world.h: one play session of the ARENA game (all the state of a game
 * in progress)
 *
 * A side-view run-and-gun in a world that goes on to the right for as long
 * as you walk: the land is GENERATED as the game moves through it (hills,
 * plateaus, pools of water, bridges: physics/landgen.h) and a CAMERA follows
 * the figure (render/camera.h). An armoured figure with a gun stands on the land: GRAVITY pulls him down, he walks over the hills, JUMP takes him
 * onto the plateaus, and FIRE shoots the way his gun points (the way he is
 * pushing: eight ways, so UP aims up without jumping).
 * Enemies come in WAVES from both sides: WALKERS over the land, FLYERS
 * through the air. One shot destroys one; one touch costs a life. Some drop
 * a PICKUP: a timed weapon or points. Here and there on the land stand
 * OBJECTS made of the engine's blocks (physics/blocks.h): CRATES, which stop
 * him and the walkers until a shot breaks them, and floating PLATFORMS to
 * jump onto. The screens are the engine's.
 *
 * The World is plain data plus the rules that change it. It never draws
 * during an update and never touches the window, so the tests can run whole
 * games headless, fast and repeatably (same seed + same inputs = same game).
 * world.c has the flow, the player and the shots; world_enemies.c the
 * enemies and pickups; world_draw.c the drawing.
 *
 * THE CONTRACT WITH THE ENGINE (see ARCHITECTURE.md): the fields and
 * functions marked "engine" below.
 *
 * Ownership: the World holds no pointers it owns. Everything is embedded
 * (fixed-size arrays with 'active' flags instead of malloc), so a World can
 * be copied, reset with world_start, or thrown away without any clean-up.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/events.h"
#include "core/math.h"
#include "core/rng.h"
#include "input/input.h"
#include "physics/ground.h"
#include "physics/landgen.h"
#include "systems/worldchanges.h"
#include "physics/blocks.h"
#include "render/camera.h"
#include "render/particle.h"
#include "render/renderer.h"
#include "render/shake.h"
#include "systems/run.h"
#include "render/art.h"
#include "core/difficulty.h"
#include "core/game_mode.h"
#include "systems/scores.h"   /* ScoreEntry: the run's entry for the tables */
#include "game/ship.h"

/* engine: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). */
typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "WAVE n / GET READY": the figure can already move and fire, no enemies yet */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* every enemy gone: a short breath before the next wave */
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
    ShipType   ship;            /* the figure played (game/ship.h); 0 = the balanced one */
    bool       cheat_ship;      /* that figure is only open thanks to the dev cheat: the run is marked cheated */
} GameSetup;

/* The pools' sizes. 'enum' constants (not #define) so the debugger knows their names. */
enum { SHOT_MAX = 32, ENEMY_MAX = 48, PICKUP_MAX = 8 };

typedef struct Shot {
    Vec2 pos, prev_pos;    /* prev_pos: where it was last tick (for smooth drawing, and its path for hits) */
    Vec2 dir;              /* which way it flies, length 1 */
    bool active;
    bool counts;           /* the shot that was aimed: it counts against the shots-in-flight limit and as a miss. A SPREAD's side shots don't. */
} Shot;

/* The timed weapons a pickup gives. */
typedef enum Weapon {
    WEAPON_PLAIN,    /* one shot the way the gun points */
    WEAPON_SPREAD,   /* three at once: one straight, one to each side */
    WEAPON_RAPID,    /* shots leave faster and more may be in flight */
} Weapon;

typedef struct Player {
    GroundBody  body;            /* where he is and how he moves (physics/ground.h); body.pos is his middle */
    Vec2  aim;             /* where the gun points, length 1: at the mouse while it is in use, else the way he last pushed */
    Vec2  cursor;          /* where the mouse points in the world (while 'mouse_aim') */
    bool  mouse_aim;       /* the mouse is aiming the gun (it moved or clicked within tune.mouse_aim_hold seconds) */
    float mouse_idle;      /* seconds since the mouse last moved or clicked */
    float safe_x;          /* the last place he stood on land or a bridge: where he comes back after falling in water */
    bool  alive;
    bool  moving;          /* walking this tick (drawing: the legs swing) */
    float invuln;          /* seconds of invulnerability left (after a respawn) */
    float dead_time;       /* seconds since he was hit (while !alive) */
    float fire_cooldown;   /* seconds until the next shot may leave */
    float stride;          /* radians: how far through a step the legs are (grows with the distance walked) */
    Weapon weapon;         /* the weapon in hand */
    float weapon_time;     /* seconds until it is the plain one again */
} Player;

typedef enum EnemyKind {
    ENEMY_WALKER,    /* comes over the land, jumps what blocks it */
    ENEMY_FLYER,     /* comes through the air, bobbing */
    ENEMY_KIND_COUNT
} EnemyKind;

typedef struct Enemy {
    GroundBody      body;        /* a walker is moved by ground_body_step; a flyer only uses pos, prev_pos */
    EnemyKind kind;
    float     phase;       /* radians: where in its bob or its step it started (so they don't move in unison) */
    bool      active;
} Enemy;

/* What a block in this world is (Block.kind). */
typedef enum ObjectKind {
    OBJECT_CRATE,      /* stands on the land; a shot breaks it, and it may hold a pickup */
    OBJECT_PLATFORM,   /* floats above the land; shots stop at it */
} ObjectKind;

/* The arena's numbers in its record of changes (systems/worldchanges.h):
 * a chunk holds at most one object, thing 0, and the one change made to
 * it is a crate broken. */
enum { CHUNK_CRATE = 0 };
enum { CRATE_BROKEN = 1 };

typedef enum PickupKind {
    PICKUP_SPREAD,   /* the SPREAD weapon for a while */
    PICKUP_RAPID,    /* the RAPID weapon for a while */
    PICKUP_POINTS,   /* just points */
    PICKUP_KIND_COUNT
} PickupKind;

typedef struct Pickup {
    GroundBody       body;       /* it pops out of the enemy and falls to the land */
    PickupKind kind;
    float      life;       /* seconds left before it fades away */
    bool       active;
} Pickup;

typedef struct World {
    GameSetup  setup;           /* engine: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* engine */
    Difficulty difficulty;      /* engine */
    ShipType   ship;            /* the figure played (the score's entry: GAME_SCORE_RUN, world_score_run) */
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
    int        wave_misses;     /* aimed shots that hit nothing this wave (the "perfect" flag) */
    RunCombo   combo;           /* the multiplier for enemy points (.level: 1, or more after quick hits; .time: seconds left for the next) */

    bool       cheated;              /* engine: a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* engine: nothing can hurt the figure (dev cheat) */
    bool       demo;                 /* engine */
    int        speed_percent;        /* engine: < 100: a slowed game, no hi-score (accessibility) */
    float      shake_strength;       /* engine: 0..1 from the settings (accessibility) */
    Shake      shake;                /* screen shake: its trauma, 0..1, decaying (render/shake.h) */

    Ground     ground;          /* a window of the land round the camera (physics/ground.h): it slides along as he walks */
    LandRules  land;            /* how the land is generated (physics/landgen.h): the tuning file's numbers and the game's seed */
    Camera     camera;          /* which part of the world is on screen (render/camera.h): it follows the figure */
    Blocks     objects;         /* the crates and platforms on the land now in the window (world_objects.c) */
    WorldChanges changes;       /* what the player changed in the land (systems/worldchanges.h): the crates broken, by chunk; when full the farthest is forgotten */
    Player     player;
    Shot       shots[SHOT_MAX];
    Enemy      enemies[ENEMY_MAX];
    int        enemies_to_spawn;   /* enemies of this wave that have not arrived yet */
    float      spawn_timer;        /* seconds until the next one arrives */
    Pickup     pickups[PICKUP_MAX];

    ParticleSystem particles;   /* effects only: never read by the rules */
    EventQueue     events;      /* engine: this tick's events; the App dispatches them */
} World;

/* ---- engine: the functions the engine calls ------------------------------ */

/* Starts a fresh game at wave 1's intro, the figure in the middle of the
 * view, near the start of the world (he drops onto the land). Emits EVT_GAME_STARTED and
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
 * Each marks the run cheated. */
void world_cheat_set_infinite_lives(World *w, bool on);
void world_cheat_set_immortal(World *w, bool on);
int  world_cheat_skip_wave(World *w);               /* straight to the next wave's intro */
void world_cheat_clear_wave(World *w);              /* every enemy gone: the wave ends */

/* ---- the game's own (drawing, the demo bot and the tests use these) ------- */

float world_player_height(const World *w);     /* how tall the figure played is, in game units */
int   world_shot_limit(const World *w);        /* aimed shots he may have in flight at once (more with RAPID) */
int   world_shots_active(const World *w);      /* shots in flight now, side shots included */
int   world_wave_enemies(int wave);            /* how many enemies wave 'wave' brings */
int   world_enemies_alive(const World *w);     /* enemies on the field now */

/* Puts an enemy of 'kind' on the field at 'pos' (the wave's own arrive at
 * the edges; the tests and the dev tools place them). False: the pool is full. */
bool world_spawn_enemy(World *w, EnemyKind kind, Vec2 pos);

/* Drops a pickup of 'kind' at 'pos'. False: the pool is full. */
bool world_drop_pickup(World *w, PickupKind kind, Vec2 pos);

/* "SPREAD", "RAPID" (for the HUD); "" for the plain weapon. */
const char *weapon_name(Weapon weapon);

/* Puts the objects of every chunk of land in the window into w->objects
 * (world_objects.c). Like the land, what stands in a chunk is a pure
 * function of the seed and the chunk's number; broken crates are left out. */
void world_place_objects(World *w);

/* The memory of broken crates, in w->changes: world_crate_broken remembers
 * that chunk's crate as broken (when WORLDCHANGES_MAX changes are
 * remembered, the one farthest from this chunk is forgotten first);
 * world_crate_is_broken asks. */
void world_crate_broken(World *w, long chunk);
bool world_crate_is_broken(const World *w, long chunk);

