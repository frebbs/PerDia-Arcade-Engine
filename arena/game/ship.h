/* =============================================================================
 * game/ship.h: the three figures the player can be, and how the figure is drawn
 *
 * The engine calls the things a player chooses between "craft" (ShipType,
 * ShipDef: the launch screen, the save file and the score tables use them).
 * In the arena a craft is a FIGURE: an armoured trooper with a gun. All three play
 * by the same rules and differ in a few numbers:
 *
 *   THE RUNNER    balanced, always open
 *   THE SPRINTER  light: faster and a little smaller, but his shots fly slower
 *   THE HEAVY     slower and bigger, but more of his shots may be in flight
 *
 * The table is data in code (a ShipDef per figure); its NUMBERS come from
 * data/tuning.cfg (one row per number, a column per figure: ship_speed...).
 *
 * UNLOCKS are decided by events (ship_unlocked_by): the App listens on the
 * event bus and remembers what was earned in the save file, so the game
 * rules never know which figures are open.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/renderer.h"
#include "render/art.h"

typedef enum ShipType {
    SHIP_BALANCED,   /* "THE RUNNER" */
    SHIP_FAST,       /* "THE SPRINTER" */
    SHIP_HEAVY,      /* "THE HEAVY" */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;         /* "THE SPRINTER" */
    const char *about;        /* one line for the launch screen */
    const char *unlock_text;  /* how to earn it ("" for the one that is always open) */
    ArtId       art;          /* its picture for the launch screen (none yet: the vector figure is drawn) */
    Color       color;        /* its neon colour (the figure, its name) */
    /* Filled in from the tuning file every time the row is read: */
    float speed;              /* x the plain walking speed */
    float shot_speed;         /* x the shot's speed */
    float hit_radius;         /* x how near something must come to hurt it (unused until something can) */
    float draw_scale;         /* x its height */
    int   extra_shots;        /* shots that may be in flight at once, on top of tune.player_shots */
} ShipDef;

/* The figure's row (an out-of-range type gives the balanced one's). The
 * pointer is into a static table: never free it, and read it at once (the
 * next call may refresh the numbers). */
const ShipDef *ship_def(ShipType type);

/* True if event 'e' earns figure 'type': the Sprinter on reaching wave
 * tune.ship_unlock_wave, the Heavy on reaching twice that wave. Never from
 * a cheated game or the demo; never for the balanced one (it needs no earning). */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* engine: draws figure 'type' for the launch screen, centred on 'pos',
 * 'height' units tall at scale 1, lit by 'lit' (1 = normal): standing, gun
 * to the right. 'tilt' is unused here (a ship leans; a man doesn't). 'art'
 * may be NULL. */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);

/* The figure as the game draws him: centred on 'pos', 'height' units
 * tall (as given: the caller applies the figure's draw_scale), his gun
 * pointing along 'aim' (length 1) and his body facing that way, his legs
 * at 'stride' radians through a step. Vectors only: filled dark plates
 * with neon outlines, limbs that bend at the knee and the elbow. */
void figure_draw(Renderer *r, ShipType type, Vec2 pos, float height, Vec2 aim, float stride, float lit);

/* Where the gun's muzzle is for that figure: shots start here. A pure
 * function of its arguments, so the rules and the drawing always agree. */
Vec2 figure_muzzle(Vec2 pos, float height, Vec2 aim);
