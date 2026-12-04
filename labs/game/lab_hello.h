/* =============================================================================
 * game/lab_hello.h: the HELLO lab, and THE TEMPLATE every lab is copied from
 *
 * What it shows: the labs themselves. On the left a neon square turns in
 * 2D screen units (render/neon.h); FIRE gives it the next colour, with a
 * flash and a sound (an event). On the right a cube is drawn in 3D through
 * a View3 (render3d/view3d.h) and the painter's mesh drawing
 * (render3d/mesh3d_oriented.h); the MOVE keys (WASD, the left stick) turn
 * it, and it drifts round by itself when left alone.
 *
 * A NEW LAB: copy this header and lab_hello.c to lab_<name>.h / .c, rename
 * 'hello' and 'Hello' throughout, and keep the four functions' shapes:
 *     void lab_<name>_start(Lab<Name> *s, Uint64 seed);
 *     void lab_<name>_update(Lab<Name> *s, const LabTick *t);
 *     void lab_<name>_draw(const Lab<Name> *s, Renderer *r, float alpha, float time);
 *     void lab_<name>_bot(const Lab<Name> *s, Input *in, Uint64 tick);
 * Then one line each in game/labs.def, game/lab_headers.h and game.cmake.
 *
 * The state's rules: fixed size (arrays with 'active' flags, never malloc),
 * no pointer it owns (a pointer to static const data is fine), and nothing
 * from outside the LabTick in start or update. game/lab.c zeroes the state
 * before start, so a field left alone starts at 0.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

typedef struct LabHello {
    float spin, prev_spin;            /* the square's turn, radians (prev_: last tick's, for smooth drawing) */
    float cube_yaw, prev_cube_yaw;    /* the cube's turn about the up axis, radians */
    float cube_pitch, prev_cube_pitch;/* and about its right axis */
    int   color;                      /* which colour of the lab's palette the square has */
    float flash;                      /* 1 just after FIRE, fading to 0 */
    int   presses;                    /* how many times FIRE recoloured it (the tests read it) */
} LabHello;

/* Starts the lab: the square still, the first colour, the cube turned a little. */
void lab_hello_start(LabHello *s, Uint64 seed);

/* One tick: the square turns, FIRE recolours it, MOVE turns the cube. */
void lab_hello_update(LabHello *s, const LabTick *t);

/* The square on the left, the cube on the right, and a line of help under each. */
void lab_hello_draw(const LabHello *s, Renderer *r, float alpha, float time);

/* Taps FIRE now and then and sweeps the cube one way and the other. */
void lab_hello_bot(const LabHello *s, Input *in, Uint64 tick);
