/* =============================================================================
 * game/lab_doors2d.h: the DOORS2D lab, places joined by doors (systems/places2d.h)
 *
 * What it shows: three small rooms, each a place of its own (only the one
 * the player is in is drawn, full size): a HALL, a STUDY east of it and a
 * VAULT north of it. A door is a bright bar on a wall, with the name of
 * the room it leads to beside it. The player's square walks with MOVE
 * (WASD); walking into a door fades the screen out, swaps the room and
 * fades it in, the square standing just inside the door back. That door
 * is drawn dashed (DISARMED) until the square has stepped out of it: the
 * re-arm rule that stops it going straight back. The vault's door is
 * locked: walking up to it gives a thud and a red flash. The key lies in
 * the study; FIRE beside it picks it up, and the vault's door turns green.
 * A small map in the corner shows the three rooms and which one is played.
 *
 * The bot bumps the locked door first, fetches the key from the study,
 * then tours: hall, vault, hall, study, hall, vault...
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "systems/places2d.h"
#include "game/lab_tick.h"

typedef struct LabDoors2d {
    Places2 places;          /* the three rooms and their four doors (filled once, at the start) */
    Travel2 trip;            /* the player's way through them: the room it is in, the fade */
    Vec2    pos, prev_pos;   /* the square's middle, now and a tick ago (screen units: a room is drawn 1:1) */
    Vec2    facing;          /* the way it last walked (a unit vector) */
    Keys2   keys;            /* the keys it holds (systems/places2d.h's set) */
    bool    key_taken;       /* the study's key is picked up */
    int     came_from;       /* the room it was in before the last door, -1 none yet */
    int     trips;           /* doors gone through (the tests read it) */
    int     bumps;           /* times a locked door told it so */
    float   bump_flash;      /* 1 just after a bump, fading to 0 */
    float   in_room;         /* seconds since it last arrived in a room (the bot looks round a while) */
} LabDoors2d;

/* Starts the lab: the rooms and doors built, the square in the hall, no key. */
void lab_doors2d_start(LabDoors2d *s, Uint64 seed);

/* One tick: MOVE walks (not while the screen is dark), the trip goes
 * through doors, FIRE by the key picks it up. */
void lab_doors2d_update(LabDoors2d *s, const LabTick *t);

/* The room the square is in, its doors, the key, the square, the map, the
 * help line, and the fade over them. */
void lab_doors2d_draw(const LabDoors2d *s, Renderer *r, float alpha, float time);

/* Walks to the locked door, then fetches the key, then tours the rooms. */
void lab_doors2d_bot(const LabDoors2d *s, Input *in, Uint64 tick);
