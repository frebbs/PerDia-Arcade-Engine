/* =============================================================================
 * game/ship.h: the three craft the player can fly
 *
 * Every craft plays by the same rules; they differ in a few numbers, so the
 * game stays readable:
 *
 *   THE ARROW   balanced, always open
 *   THE DART    light: faster and a little smaller, but its shot flies slower
 *   THE WEDGE   heavy: slower and broader (easier to hit), but TWO of its
 *               shots may be in flight at once
 *
 * The table is data in code (a ShipDef per craft); its NUMBERS come from
 * data/tuning.cfg (one row per number, a column per craft: ship_speed...).
 *
 * UNLOCKS are decided by events (ship_unlocked_by): the App listens on the
 * event bus and remembers what was earned in the save file, so the game
 * rules never know which craft are open.
 *
 * The engine uses ShipType, SHIP_COUNT, ship_def (name, about, unlock_text,
 * color and the three numbers the launch screen prints), ship_unlocked_by
 * and ship_draw. The save file keeps the craft earned by position
 * (ship_2_unlocked, ship_3_unlocked...; engine 0.28), so the names below are
 * the game's own (SHIP_FAST and SHIP_HEAVY are no longer the engine's).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/renderer.h"
#include "render/art.h"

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

/* The craft's row (an out-of-range type gives the balanced one's). The
 * pointer is into a static table: never free it, and read it at once (the
 * next call may refresh the numbers). */
const ShipDef *ship_def(ShipType type);

/* True if event 'e' earns craft 'type': the Dart on reaching wave
 * tune.ship_unlock_wave, the Wedge on reaching the top combo. Never from a
 * cheated game or the demo; never for the balanced craft (it needs no earning). */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* Draws craft 'type' centred on 'pos', 'height' units tall at scale 1 (its
 * own draw_scale is applied here), leaning by 'tilt' (-1..1) and lit by
 * 'lit' (1 = normal). The sprite if 'art' has it, else the vector hull.
 * 'art' may be NULL. */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);
