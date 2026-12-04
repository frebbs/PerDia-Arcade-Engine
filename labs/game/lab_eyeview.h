/* =============================================================================
 * game/lab_eyeview.h: the EYEVIEW lab, a plane seen from inside it
 *
 * What it shows: render/eyeview.h, the 2D-to-1D projection. Above, a plane
 * seen from above: eight shapes (triangles, a square, a pentagon, a
 * hexagon, an octagon, a thin triangle, an oblong) turning slowly, and an
 * eye among them with its fan of rays drawn faintly, each ray as bright as
 * the fog lets through. Below, across the bottom of the screen, the line
 * that eye sees (eyeview_draw_strip): each shape a band of its colour,
 * brightest where it is nearest, darkening towards its edges as fast as
 * its corners fall away. A readout names the shape straight ahead and its
 * profile's sharpness (about 1.7 for a triangle seen point-first, 0 for a
 * face seen square-on).
 *
 * Controls: WASD (MOVE) walks the eye (W forward, S back, A and D to the
 * sides); the arrows (LOOK) turn it; FIRE cycles the fog (light, thick,
 * clear air). The bot walks a loop through the middle of the ring of
 * shapes, looking at each in turn, and changes the fog now and then.
 *
 * The state: the eye (and last tick's, to draw between), the shapes'
 * common turn, the shapes themselves (rebuilt each tick from a table in
 * the .c), the fog's index, the readout and the bot's next waypoint. Fixed
 * size, no pointer; every field 4 bytes, so no padding.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/math.h"
#include "input/input.h"
#include "render/eyeview.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

enum {
    LAB_EYEVIEW_SHAPES = 8,          /* the shapes in the plane */
    LAB_EYEVIEW_READ_COLUMNS = 160,  /* the columns the rules cast to read the shape ahead */
};

typedef struct LabEyeview {
    Vec2     pos, prev_pos;          /* the eye, screen units (the plane is drawn 1:1) */
    float    facing, prev_facing;    /* the direction it looks, radians (y down: clockwise) */
    float    spin;                   /* the shapes' common turn, radians */
    EyeShape shapes[LAB_EYEVIEW_SHAPES];
    int      fog;                    /* which fog (0 light, 1 thick, 2 clear air) */
    int      presses;                /* FIRE presses (the tests read it) */
    int      ahead;                  /* the shape in the middle column, or -1 */
    float    sharpness;              /* its profile's sharpness (when ahead >= 0) */
    float    drop;                   /* and how much its brightness drops to its edges */
    int      waypoint;               /* the bot's next point on its loop */
    int      laps;                   /* loops the eye has walked (the tests read it) */
} LabEyeview;

/* Starts the lab: the eye in the middle facing right, the light fog. */
void lab_eyeview_start(LabEyeview *s, Uint64 seed);

/* One tick: MOVE walks, LOOK turns, FIRE cycles the fog; the shapes turn
 * and the shape ahead is read. */
void lab_eyeview_update(LabEyeview *s, const LabTick *t);

/* The plane from above with the eye's rays, and the eye's line in a strip
 * across the bottom. */
void lab_eyeview_draw(const LabEyeview *s, Renderer *r, float alpha, float time);

/* Walks the loop of waypoints, turning towards the next, and taps FIRE
 * every few seconds. */
void lab_eyeview_bot(const LabEyeview *s, Input *in, Uint64 tick);
