/* =============================================================================
 * game/lab_dvec3.h: the DVEC3 lab: a scene a billion metres out, drawn two ways
 *
 * What it shows: render3d/dvec3.h. A ring of marker cubes, a few pillars
 * inside it, a beacon and a floor grid sit about 1e9 m from the world's
 * origin (every place a DVec3). The camera flies round them. FIRE switches
 * how they are drawn:
 *   - DOUBLES: every place is made relative to a floating origin
 *     (DVec3Origin) in doubles first, so the View3 only sees small floats:
 *     the scene is steady, and the origin rebases as the camera flies on;
 *   - FLOATS: every place is rounded to a float as it is (dvec3_to_vec3):
 *     out there floats are 64 m apart, so cubes collapse or swell to the
 *     64 m grid, and the whole scene jumps in steps as the camera moves.
 *
 * Controls: WASD flies (W forward, A / D sideways), the arrows turn and
 * look up and down, the wheel (two fingers on a trackpad) pushes forward or
 * back, FIRE (Space, a click) switches FLOATS / DOUBLES, ALT (Shift, a
 * right click) goes back to the start. Left alone, the camera circles the
 * scene by itself, looking in.
 *
 * The state: fixed size, no pointers, no padding (doubles first, then
 * floats and ints in a multiple of eight bytes), so replays compare equal.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "render3d/dvec3.h"
#include "game/lab_tick.h"

/* How many markers the scene has (game/lab_dvec3.c places them). */
enum { LAB_DVEC3_MARKERS = 23 };

typedef struct LabDvec3 {
    DVec3       markers[LAB_DVEC3_MARKERS];   /* each marker's middle, in the world's doubles (metres) */
    DVec3       cam, prev_cam;                /* the camera's place now and a tick ago (for smooth drawing) */
    DVec3Origin origin;                       /* the floating origin the DOUBLES drawing measures from */
    float       yaw, prev_yaw;                /* the camera's heading, radians (0: north, +z) */
    float       pitch, prev_pitch;            /* how far it looks down, radians */
    int         floats;                       /* 1: drawn with plain floats; 0: relative to the origin */
    int         toggles;                      /* how many times FIRE switched (the tests read it) */
    float       flash;                        /* 1 just after a switch, fading to 0 */
    float       idle;                         /* seconds since a flying key was last held: the autopilot starts after a moment */
} LabDvec3;

/* Starts the lab: the markers placed, the camera south of them looking
 * north, drawn with DOUBLES, the origin at the camera. */
void lab_dvec3_start(LabDvec3 *s, Uint64 seed);

/* One tick: the camera flies (or circles by itself), the origin follows it,
 * FIRE switches the drawing, ALT goes back to the start. */
void lab_dvec3_update(LabDvec3 *s, const LabTick *t);

/* The scene through a View3, fed floats one of the two ways, and the
 * readouts: the way it is drawn, the camera's place, the origin's rebases. */
void lab_dvec3_draw(const LabDvec3 *s, Renderer *r, float alpha, float time);

/* Flies a loop of turns, climbs and strafes with rests between (the
 * autopilot's turns), and switches FLOATS / DOUBLES every three seconds. */
void lab_dvec3_bot(const LabDvec3 *s, Input *in, Uint64 tick);
