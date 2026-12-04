/* =============================================================================
 * game/ship.h: the three heroes the player can be, and how one is drawn
 *
 * The engine calls the things a player chooses between "craft" (ShipType,
 * ShipDef: the launch screen, the save file and the score tables use them).
 * In the rooms game a craft is a HERO seen from above. All three play by
 * the same rules and differ in a few numbers:
 *
 *   THE SCOUT    balanced, always open
 *   THE RUNNER   faster and a little smaller, but his shots fly slower
 *   THE GUARD    slower and bigger, but more of his shots may be in flight
 *
 * The table is data in code (a ShipDef per hero); its NUMBERS come from
 * data/tuning.cfg (one row per number, a column per hero: ship_speed...).
 *
 * UNLOCKS are decided by events (ship_unlocked_by): the App listens on the
 * event bus and remembers what was earned in the save file, so the game
 * rules never know which heroes are open.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/renderer.h"
#include "render/art.h"

typedef enum ShipType {
    SHIP_BALANCED,   /* "THE SCOUT" */
    SHIP_FAST,       /* "THE RUNNER" */
    SHIP_HEAVY,      /* "THE GUARD" */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;         /* "THE RUNNER" */
    const char *about;        /* one line for the launch screen */
    const char *unlock_text;  /* how to earn it ("" for the one that is always open) */
    ArtId       art;          /* its picture for the launch screen (none yet: the vector hero is drawn) */
    Color       color;        /* its neon colour */
    /* Filled in from the tuning file every time the row is read: */
    float speed;              /* x the plain walking speed */
    float shot_speed;         /* x the shot's speed */
    float hit_radius;         /* x how near a crawler must come to hurt it */
    float draw_scale;         /* x its size */
    int   extra_shots;        /* shots that may be in flight at once, on top of tune.player_shots */
} ShipDef;

/* The hero's row (an out-of-range type gives the balanced one's). The
 * pointer is into a static table: never free it, and read it at once (the
 * next call may refresh the numbers). */
const ShipDef *ship_def(ShipType type);

/* True if event 'e' earns hero 'type': the Runner on reaching room
 * tune.ship_unlock_wave, the Guard on reaching twice that room. Never from
 * a cheated game or the demo; never for the balanced one. */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* engine: draws hero 'type' for the launch screen, centred on 'pos',
 * 'height' units across at scale 1, lit by 'lit' (1 = normal), facing
 * right. 'tilt' is unused here. 'art' may be NULL. */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);

/* The hero as the game draws him, from above: a round body 'size' units
 * across (as given: the caller applies draw_scale), his gun pointing along
 * 'aim' (length 1). */
void hero_draw(Renderer *r, ShipType type, Vec2 pos, float size, Vec2 aim, float lit);

/* Where the gun's muzzle is: shots start here. A pure function of its
 * arguments, so the rules and the drawing always agree. */
Vec2 hero_muzzle(Vec2 pos, float size, Vec2 aim);
