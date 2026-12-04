/* =============================================================================
 * game/ship.h: the three fighters the player can fly
 *
 *   THE LANCER    balanced, always open
 *   THE WASP      quick to turn and fast, a light shield (open from wave 4)
 *   THE BASTION   slow and heavy, a big shield, starts with seekers (opened
 *                 by the achievement DOCK MASTER: GAME_SHIP_ACHIEVEMENT)
 *
 * The table is data in code (a ShipDef per fighter); its NUMBERS come from
 * data/tuning.cfg (one row per number, a column per fighter: craft_thrust...).
 * The engine uses ShipType, SHIP_COUNT, ship_def (name, about, unlock_text, art,
 * color), ship_unlocked_by and ship_draw; the launch screen's line of
 * numbers is orbit_launch_lines (GAME_LAUNCH_LINES, game/game_info.h).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/renderer.h"
#include "render/art.h"

typedef enum ShipType {
    SHIP_BALANCED,   /* "THE LANCER" */
    SHIP_FAST,       /* "THE WASP" */
    SHIP_HEAVY,      /* "THE BASTION" */
    SHIP_COUNT
} ShipType;

typedef struct ShipDef {
    const char *name;
    const char *about;
    const char *unlock_text;
    ArtId       art;
    Color       color;
    /* Filled in from the tuning file every time the row is read: */
    float thrust;        /* metres per second per second at full thrust */
    float top_speed;     /* metres per second without the afterburner */
    float turn;          /* x the turn rates */
    float shield;        /* shield points */
    float radius;        /* metres: what touches it */
    float draw_scale;    /* x its drawn size */
    int   seekers;       /* seekers it starts with */
} ShipDef;

/* The fighter's row (an out-of-range type gives the Lancer's). The pointer
 * is into a static table: never free it, and read it at once. */
const ShipDef *ship_def(ShipType type);

/* True if event 'e' earns fighter 'type': the Wasp on reaching wave
 * tune.ship_unlock_wave. (The Bastion is earned by an achievement.) Never
 * from a cheated game or the demo. */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* Draws fighter 'type' centred on 'pos', 'height' units tall: its mesh in
 * 3D, seen from above and behind, turned a little by 'tilt' (-1..1), lit by
 * 'lit'; or its picture if 'art' has one. 'art' may be NULL. */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);
