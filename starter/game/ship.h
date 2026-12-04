/* =============================================================================
 * game/ship.h: the player's craft (the launch screen's choice) and his shape
 *
 * The engine's launch screen lets the player pick a craft: SHIP_COUNT of
 * them, the first always open. This game has one; ship_draw shows it on the
 * launch screen with the player's shape (player_draw, game/world_draw.c).
 * The header is optional: a game with no craft to choose
 * deletes it and ship.c, and the engine's default (one unnamed craft,
 * drawn as nothing) takes its place.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "core/events.h"
#include "core/math.h"
#include "render/art.h"
#include "render/renderer.h"

typedef enum ShipType {
    SHIP_BALANCED,
    SHIP_COUNT
} ShipType;

/* engine: what the launch screen prints about a craft. speed, shot_speed and
 * extra_shots make its line of numbers (states/launch_lines.h). */
typedef struct ShipDef {
    const char *name;         /* on the launch screen */
    const char *about;        /* one line under it */
    const char *unlock_text;  /* how to earn it ("" for one that is always open) */
    Color       color;        /* its neon colour */
    float       speed;        /* x the plain speed */
    float       shot_speed;   /* x the plain shot speed */
    int         extra_shots;  /* shots in flight on top of tune.player_shots */
} ShipDef;

/* engine: the craft's definition (a pointer into a table built into the program: never freed). */
const ShipDef *ship_def(ShipType type);

/* engine: true when event 'e' unlocks craft 'type' (never: the one craft is open). */
bool ship_unlocked_by(ShipType type, const GameEvent *e);

/* engine: the craft on the launch screen, 'height' units tall. */
void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit);
