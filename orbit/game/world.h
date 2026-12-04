/* =============================================================================
 * game/world.h: one play session of PERDIA ORBIT (all the state of a game in
 * progress)
 *
 * A fighter flies every way (yaw, pitch and roll) round THE SPINDLE, a ring
 * station in orbit round a gas giant. Raiders hunt the fighter, bombers make
 * for the ring and seed a SWARM on its hull that spreads cell by cell, mines
 * drift in clusters, rocks tumble past. Shooting the swarm off the hull, or
 * flying power cells (from broken rocks) through the dock in the middle of
 * the station, cleans it; if the swarm takes too much of the ring the
 * station is lost and so is the game.
 *
 * The World is plain data plus the rules that change it (world.c and the
 * modules it calls: flight.c, station.c, foes.c, rocks.c, arms.c). It never
 * draws during an update and never touches the window, so the tests run
 * whole games headless, fast and repeatably (same seed + same inputs = same
 * game). Drawing (scene_draw.c, hud_draw.c) only reads it.
 *
 * THE CONTRACT WITH THE ENGINE is the sample game's (ARCHITECTURE.md): the
 * functions world_start / update / draw / hiscore_counts / set_speed /
 * music_intensity / apply_autofire and the cheats, and the fields marked
 * "engine" below. Everything else is the game's own.
 *
 * Axes, as render3d has them: x east, y up, z north. The station's middle is
 * the origin and its ring lies flat (in the x-z plane). Units are metres.
 *
 * Ownership: the World holds no pointers it owns. Everything is embedded
 * (fixed arrays with 'active' flags instead of malloc), so a World can be
 * copied, reset with world_start, or thrown away without any clean-up. It is
 * big (about 300 KB: the effects pool, the event queue, the hull's grid), so
 * the App and the tests keep it in static memory.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/difficulty.h"
#include "core/events.h"
#include "core/game_mode.h"
#include "systems/scores.h"   /* ScoreEntry: the run's entry for the tables */
#include "core/rng.h"
#include "input/input.h"
#include "physics/aim3d.h"
#include "physics/spread.h"
#include "render/art.h"
#include "render/renderer.h"
#include "render/shake.h"
#include "render3d/chase3d.h"
#include "render3d/math3d.h"
#include "render3d/orient3d.h"
#include "render3d/particle3d.h"
#include "systems/rack.h"
#include "systems/run.h"
#include "ui/inventory.h"
#include "ui/speech.h"
#include "game/ship.h"

/* engine: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). */
typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "WAVE n / GET READY": fly and shoot, no foes yet */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* every foe down: a breath before the next wave */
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
    ShipType   ship;            /* the fighter flown (game/ship.h) */
    bool       cheat_ship;      /* that fighter is only open thanks to the dev cheat */
} GameSetup;

/* The pools' sizes. 'enum' constants (not #define) so the debugger knows them. */
enum { FOE_MAX = 40, ROCK_MAX = 32, SHOT_MAX = 96, BOLT_MAX = 64, PICKUP_MAX = 24 };

/* The swarm's grid on the ring: cells round the ring (u) by cells round the
 * tube (v). Both directions wrap: the surface of a ring is a torus. */
enum { HULL_U = 64, HULL_V = 12 };

/* The weapons, the slots of the rack (systems/rack.h). PULSE never runs out. */
typedef enum WeaponId { WEAPON_PULSE, WEAPON_FAN, WEAPON_SEEKER, WEAPON_FLAK, WEAPON_COUNT } WeaponId;

typedef enum FoeKind { FOE_RAIDER, FOE_BOMBER, FOE_MINE, FOE_KIND_COUNT } FoeKind;

/* A foe. Raiders and bombers fly nose first (heading: length 1); a mine
 * drifts and spins. */
typedef struct Foe {
    Vec3    pos, prev_pos, vel;
    Vec3    heading, prev_heading;   /* where its nose points (length 1) */
    float   bank, prev_bank;         /* radians: leaning into its turns (looks only) */
    Vec3    goal;                    /* a bomber's place on the ring */
    FoeKind kind;
    int     hp;
    float   fire_cooldown;           /* seconds until a raider may fire again */
    float   flash;                   /* seconds of the white flash after a hit */
    float   armed;                   /* a mine: seconds since the fighter came near (it blows at tune.mine_fuse); -1 = not armed */
    float   age;
    Uint32  serial;                  /* which foe this is: a new number for every foe spawned, so a seeker can tell its target from a later foe in the same slot */
    bool    active;
} Foe;

/* A tumbling rock. Big ones break into two smaller ones; the smallest may
 * leave a power cell. */
typedef struct Rock {
    Vec3  pos, prev_pos, vel;
    Quat  q, prev_q;                 /* its orientation (render3d/orient3d.h) */
    Quat  spin;                      /* the turn it makes each tick */
    int   size;                      /* 3 big, 2, 1 small */
    int   hp;
    int   shape;                     /* which of the rock meshes */
    float flash;
    bool  active;
} Rock;

/* A shot of the player's: a pulse bolt, a fan pellet, a seeker, a flak shell. */
typedef struct Shot {
    Vec3     pos, prev_pos, vel;
    float    life;                   /* seconds left */
    float    fuse;                   /* a flak shell bursts when this runs out (0: on impact only) */
    WeaponId weapon;
    int      target;                 /* a seeker's foe (index), or -1 */
    Uint32   target_serial;          /* that foe's Foe.serial when the seeker was fired */
    int      damage;
    bool     active;
} Shot;

/* A raider's bolt, flying at the fighter. */
typedef struct Bolt {
    Vec3  pos, prev_pos, vel;
    float life;
    bool  active;
} Bolt;

typedef enum PickupKind { PICKUP_CELL, PICKUP_CRATE } PickupKind;

/* Something to fly into: a power cell (carried, then docked) or a weapon crate. */
typedef struct Pickup {
    Vec3       pos, prev_pos, vel;
    PickupKind kind;
    WeaponId   weapon;               /* a crate's */
    float      life;                 /* seconds before it fades away */
    float      spin;                 /* radians (looks only) */
    bool       active;
} Pickup;

/* The player's fighter. */
typedef struct Fighter {
    Vec3  pos, prev_pos, vel;
    Quat  q, prev_q;                 /* its orientation: right, up and forward come from quat_to_basis */
    float shield;                    /* 0 .. the fighter's shield; at 0 the next hit destroys it */
    float shield_wait;               /* seconds until the shield starts to recharge */
    float boost;                     /* the afterburner's charge, 0..1 */
    bool  boosting;
    float throttle;                  /* 0..1 how hard it thrusts this tick (the exhaust, the HUD) */
    float fire_cooldown;
    int   gun;                       /* which wing gun fires next (0 / 1) */
    float invuln;                    /* seconds of invulnerability after a respawn */
    float hit_flash;                 /* seconds of the red flash after a hit (the HUD) */
    bool  alive;
    float dead_time;
    bool  in_dock;                   /* inside the dock this tick */
    bool  outside;                   /* beyond the patrol radius this tick */
} Fighter;

/* The station: the ring turns, the hub and its dock stand still. */
typedef struct Station {
    float  spin, prev_spin;          /* radians the ring has turned */
    Spread swarm;                    /* the swarm on the ring's hull: HULL_U x HULL_V cells (physics/spread.h) */
    float  spread_timer;             /* seconds until the swarm's next step */
    float  pulse;                    /* seconds since the swarm last grew (the hull flashes) */
} Station;

typedef struct World {
    GameSetup  setup;           /* engine: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* engine */
    Difficulty difficulty;      /* engine */
    ShipType   ship;            /* the fighter flown (the score's entry: GAME_SCORE_RUN, world_score_run) */
    Uint64     seed;
    Rng        rng;             /* the rules' randomness (seeded from 'seed') */

    WorldPhase phase;           /* engine */
    float      phase_time;      /* engine: seconds in the current phase */
    float      time;            /* seconds since the game started (for animation) */

    int        wave;            /* the score's entry (GAME_SCORE_RUN: world_score_run) */
    int        score;           /* the score's entry (GAME_SCORE_RUN: world_score_run) */
    int        lives;           /* lives left */
    int        hi_score;        /* the table's best, shown in the HUD (GAME_SCORE_BEST: world_score_best) */
    int        next_extra_life;
    bool       wave_life_lost;  /* a life was lost this wave (the "flawless" flag) */
    int        wave_misses;     /* shots that hit nothing this wave (the "perfect" flag) */
    RunCombo   combo;           /* the multiplier for kills (.level: 1, or more after quick ones; .time: seconds left for the next) */

    bool       cheated;              /* engine: a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* engine */
    bool       demo;                 /* engine */
    int        speed_percent;        /* engine */
    float      shake_strength;       /* engine: 0..1 from the settings (accessibility) */
    Shake      shake;                /* screen shake: its trauma, 0..1, decaying (render/shake.h) */

    /* The game's own settings (game/settings.def), set by orbit_apply_settings. */
    float      mouse_speed;          /* x tune.mouse_turn */
    bool       invert_pitch;
    bool       cockpit;              /* the view from the cockpit, not from behind */
    bool       aim_help;             /* the pulse leans towards a locked foe */

    Fighter    fighter;
    Station    station;
    Foe        foes[FOE_MAX];
    Rock       rocks[ROCK_MAX];
    Shot       shots[SHOT_MAX];
    Bolt       bolts[BOLT_MAX];
    Pickup     pickups[PICKUP_MAX];
    int        to_spawn[FOE_KIND_COUNT];   /* foes of this wave still to come, by kind */
    Uint32     foe_serial;      /* the last Foe.serial given out; counts up with every foe spawned */
    float      spawn_timer;

    Rack       rack;            /* the weapons and their rounds (systems/rack.h) */
    Aim3Lock   lock;            /* the target lock (physics/aim3d.h) */
    bool       lock_was_locked;
    Inventory  cargo;           /* power cells carried (ui/inventory.h): items are PICKUP_CELL */
    Speech     radio;           /* the station's words (ui/speech.h) */

    /* The camera (render3d/chase3d.h), moved in the tick so the rules and
     * the tests can see it (and drawing only blends the last two). */
    Chase3     cam;

    Particles3 fx;              /* effects only: never read by the rules */
    EventQueue events;          /* engine: this tick's events; the App dispatches them */
} World;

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

/* ---- shared by the game's own modules (world.c) ------------------------- */

/* Adds an event to this tick's queue, with the snapshot every event
 * carries. 'at' is where it happened (only its x is kept, for panning). */
void world_emit(World *w, EventType type, int value, Vec3 at);

/* Points, times the difficulty's multiplier and 'combo' times; may earn an
 * extra life. */
void world_add_score(World *w, int points, Vec3 at);

/* A kill: raises the combo when it follows another quickly. */
void world_combo_hit(World *w, Vec3 at);


/* The fighter is hit for 'damage': the shield takes it, and with no shield
 * left the fighter is destroyed. 'what' is EVT_PLAYER_HIT's value (a FoeKind,
 * or FOE_KIND_COUNT for a rock or the station). */
void world_hurt_fighter(World *w, float damage, int what);

/* How many foes are flying (all kinds), and of one kind. */
int world_foes_alive(const World *w);
int world_foes_alive_of(const World *w, FoeKind kind);

/* How many foes of each kind wave 'wave' brings on difficulty 'd'. */
int world_wave_foes(int wave, Difficulty d, FoeKind kind);

/* The share of the ring's hull the swarm holds, 0..1. */
float world_swarm_share(const World *w);
