/* =============================================================================
 * game/world.h: one play session of the ROOMS game (all the state of a game
 * in progress)
 *
 * A top-down game: you look at a walled room from above. The hero walks in
 * eight directions, is stopped by the walls and slides along them, and
 * fires the way he faces. Each wave is a room with CRAWLERS in it: they
 * come for him round the walls; one shot destroys one, one touch costs a
 * life. Clear the room and the next one opens, with more crawlers.
 *
 * CLASSIC plays three hand-made rooms in turn, each one screen big. ENDLESS
 * and DAILY play GENERATED maps of rooms and corridors several screens big
 * (physics/mapgen.h): a camera follows the hero (render/camera.h), the
 * crawlers find their way to him round the walls (physics/flow.h), and
 * there are chests to open: one of them LOCKED, with a KEY somewhere to
 * pick up, carry (ui/inventory.h) and use on it; the hero says what he
 * finds (ui/speech.h) and the thing under the pointer is named. The mouse
 * works throughout: it turns the hero,
 * a LEFT click walks him to the spot (round the walls), the RIGHT button
 * fires.
 *
 * It exists to show (and to test) that the engine carries a top-down
 * tile-map game as well as the sample's fixed shooter and the arena's
 * side view with gravity: the room is the engine's Tilemap
 * (physics/tilemap.h); everything else here is ordinary game code.
 *
 * The World is plain data plus the rules that change it. It never draws
 * during an update and never touches the window, so the tests can run whole
 * games headless, fast and repeatably (same seed + same inputs = same game).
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
#include "physics/tilemap.h"
#include "physics/flow.h"
#include "physics/mapgen.h"
#include "render/camera.h"
#include "render/particle.h"
#include "render/renderer.h"
#include "render/shake.h"
#include "systems/run.h"
#include "render/art.h"
#include "ui/inventory.h"
#include "ui/speech.h"
#include "core/difficulty.h"
#include "core/game_mode.h"
#include "systems/scores.h"   /* ScoreEntry: the run's entry for the tables */
#include "game/ship.h"

/* engine: the screens ask for PHASE_PLAYING (play time counts) and
 * PHASE_GAME_OVER (the score tables, "play again"). */
typedef enum WorldPhase {
    PHASE_WAVE_INTRO,   /* "ROOM n / GET READY": the hero can already move and fire, the crawlers wait */
    PHASE_PLAYING,
    PHASE_WAVE_CLEAR,   /* every crawler gone: a short breath before the next room */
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
    ShipType   ship;            /* the hero played (game/ship.h); 0 = the balanced one */
    bool       cheat_ship;      /* that hero is only open thanks to the dev cheat: the run is marked cheated */
} GameSetup;

/* The pools' sizes, and the room's: 32 x 17 cells of 60 units under the HUD strip. */
enum { SHOT_MAX = 16, ENEMY_MAX = 40, ROOM_COLS = 32, ROOM_ROWS = 17, ROOM_LAYOUTS = 3 };

/* What the hero can carry (the numbers kept in the Inventory). */
typedef enum ItemKind { ITEM_NONE, ITEM_KEY } ItemKind;

typedef struct Shot {
    Vec2 pos, prev_pos;    /* prev_pos: where it was last tick (for smooth drawing, and its path for hits) */
    Vec2 dir;              /* which way it flies, length 1 */
    bool active;
} Shot;

typedef struct Player {
    Vec2  pos, prev_pos;   /* his middle */
    Vec2  aim;             /* the way he faces, length 1: at the mouse while it is in use, else the way he last moved */
    Vec2  cursor;          /* where the mouse points on the map (once it has been used) */
    bool  mouse_aim;       /* the mouse is turning him (it moved or clicked within tune.mouse_aim_hold seconds) */
    float mouse_idle;      /* seconds since the mouse last moved or clicked */
    Vec2  goal;            /* where a click told him to walk (while 'has_goal') */
    bool  has_goal;
    bool  alive;
    float invuln;          /* seconds of invulnerability left (after a respawn) */
    float dead_time;       /* seconds since he was hit (while !alive) */
    float fire_cooldown;   /* seconds until the next shot may leave */
} Player;

typedef struct Enemy {
    Vec2  pos, prev_pos;
    Vec2  wander;          /* while 'wander_time' runs: the way it goes instead of straight at the hero (a wall was in its way) */
    float wander_time;
    float phase;           /* radians: where in its wriggle it started (drawing only) */
    bool  active;
} Enemy;

typedef struct World {
    GameSetup  setup;           /* engine: how this game was started ("play again" reuses it) */
    GameMode   mode;            /* engine */
    Difficulty difficulty;      /* engine */
    ShipType   ship;            /* the hero played (the score's entry: GAME_SCORE_RUN, world_score_run) */
    Uint64     seed;
    Rng        rng;             /* the rules' randomness (seeded from 'seed') */

    WorldPhase phase;           /* engine */
    float      phase_time;      /* engine: seconds in the current phase */
    float      time;            /* seconds since the game started (for animation) */

    int        wave;            /* the room's number; the score's entry (GAME_SCORE_RUN, world_score_run) */
    int        score;           /* the score's entry (GAME_SCORE_RUN: world_score_run) */
    int        lives;           /* lives left */
    int        hi_score;        /* the table's best, shown in the HUD (GAME_SCORE_BEST: world_score_best) */
    int        next_extra_life; /* the score that earns the next life */
    bool       wave_life_lost;  /* a life was lost in this room (the "flawless" flag) */
    int        wave_misses;     /* shots that hit nothing in this room (the "perfect" flag) */
    RunCombo   combo;           /* the multiplier for crawler points (.level: 1, or more after quick hits; .time: seconds left for the next) */

    bool       cheated;              /* engine: a dev cheat was used: nothing counts */
    bool       cheat_infinite_lives;
    bool       cheat_immortal;       /* engine: nothing can hurt the hero (dev cheat) */
    bool       demo;                 /* engine */
    int        speed_percent;        /* engine: < 100: a slowed game, no hi-score (accessibility) */
    float      shake_strength;       /* engine: 0..1 from the settings (accessibility) */
    Shake      shake;                /* screen shake: its trauma, 0..1, decaying (render/shake.h) */

    Tilemap    room;            /* this wave's map (physics/tilemap.h): one hand-made room, or generated rooms and corridors */
    bool       generated;       /* the map was generated (ENDLESS, DAILY): bigger than the screen, with chests */
    MapRoom    rooms[MAP_ROOMS_MAX];   /* a generated map's rooms (physics/mapgen.h); rooms[0] is where the hero starts */
    int        room_count;
    Camera     camera;          /* which part of the map is on screen: it follows the hero on a generated map */
    FlowField  to_hero;         /* the way to the hero from every cell (physics/flow.h): built again when he changes cell */
    int        hero_col, hero_row;     /* the cell 'to_hero' was built for */
    FlowField  to_goal;         /* the way to the spot that was clicked */
    Inventory  carried;         /* what the hero has picked up on this map (ui/inventory.h): ItemKind numbers */
    Speech     said;            /* the line over his head, while it shows (ui/speech.h) */
    int        thing_col, thing_row;   /* the cell he last stood on: a locked chest speaks once when he steps onto it, not every tick */
    Player     player;
    Shot       shots[SHOT_MAX];
    Enemy      enemies[ENEMY_MAX];

    ParticleSystem particles;   /* effects only: never read by the rules */
    EventQueue     events;      /* engine: this tick's events; the App dispatches them */
} World;

/* ---- engine: the functions the engine calls ------------------------------ */

/* Starts a fresh game in room 1, the hero on its start mark. Emits
 * EVT_GAME_STARTED and EVT_WAVE_STARTED. 'setup' is only read (and copied):
 * it may even point at w->setup itself. */
void world_start(World *w, const GameSetup *setup);

/* One fixed tick (dt is always GAME_TICK_DT). The events queue is cleared
 * at the start of every update, so it holds only this tick's events. */
void world_update(World *w, const Input *in, float dt);

/* Draws the room and the HUD (world_draw.c). 'alpha' (0..1) interpolates
 * between the last two ticks. 'art' may be NULL (vector shapes only). */
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha);

/* The score, for the engine's GAME_SCORE_RUN and GAME_SCORE_BEST hooks
 * (named in game/game_info.h): world_hiscore_counts says whether this run
 * may enter the tables (no cheat, full speed, not the demo);
 * world_score_run fills the run's entry ('entry' is the caller's) and
 * answers the same; world_score_best is handed the table's best, for the HUD. */
bool  world_hiscore_counts(const World *w);
bool  world_score_run(const World *w, ScoreEntry *entry);
void  world_score_best(World *w, int best);
void  world_set_speed(World *w, int percent);            /* the accessibility game speed: below 100 marks the run */
float world_music_intensity(const World *w);             /* 0 (calm) .. 1 (full) */
void  world_apply_autofire(const World *w, Input *in);   /* holds FIRE in the given input copy */

/* Dev cheats (Debug builds bind keys to them; the tests call them directly).
 * Each marks the run cheated. */
void world_cheat_set_infinite_lives(World *w, bool on);
void world_cheat_set_immortal(World *w, bool on);
int  world_cheat_skip_wave(World *w);               /* straight to the next room */
void world_cheat_clear_wave(World *w);              /* every crawler gone: the room is cleared */

/* ---- the game's own (drawing, the demo bot and the tests use these) ------- */

int  world_shot_limit(const World *w);        /* shots the hero may have in flight at once */
int  world_shots_active(const World *w);      /* shots in flight now */
int  world_wave_enemies(int wave);            /* how many crawlers room 'wave' holds */
int  world_enemies_alive(const World *w);     /* crawlers in the room now */
int  world_room_layout(int wave);             /* which of the ROOM_LAYOUTS room 'wave' uses (CLASSIC) */
int  world_chests_left(const World *w);       /* chests still closed on the map, the locked one too */
InventoryBar world_inventory_bar(void);       /* where the row of carried things is on screen (from the tuning file) */
const char *world_thing_name(char cell);      /* what a map cell holds, in words ("CHEST"), or NULL for floor and wall */

/* Puts a crawler at 'pos' (the room's own are placed when it opens; the
 * tests place them). False: the pool is full. */
bool world_spawn_enemy(World *w, Vec2 pos);
