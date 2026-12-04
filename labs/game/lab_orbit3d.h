/* =============================================================================
 * game/lab_orbit3d.h: the ORBIT 3D lab: orbits stepped tick by tick
 * (render3d/orbit3d.h) beside orbits from the clock (render3d/kepler.h)
 *
 * What it shows, from above (the orbits' plane is y = 0, drawn flat): a
 * planet with the sun to its left and its shadow drawn behind it to the
 * right as a cone, dark in the middle with a soft edge (the penumbra) that
 * widens with the distance. A BODY goes round on a circle stepped by
 * velocity Verlet (orbit_step), beside its GHOST, the same orbit placed by
 * the clock alone (kepler_position): the two stay together, and the HUD
 * gives how far apart. A CRAFT on a wider orbit can be pushed: FIRE pushes
 * it along its velocity (prograde: the far side of its orbit rises), ALT
 * against it (retrograde: the far side falls). The orbit it is on is found
 * from its place and velocity (orbit_kepler_from_state) and drawn, so each
 * push shows its change at once. Body and craft dim inside the shadow.
 *
 * The HUD: each one's period and speed, and the craft's light: SUNLIT,
 * PENUMBRA or SHADOW (orbit_sunlight). A craft that strikes the planet or
 * leaves the screen's reach starts again where it began.
 *
 * Controls: FIRE (held): push prograde; ALT (held): push retrograde. The
 * bot pushes one way, then the other, in turn.
 *
 * The state is fixed size and owns no pointer: OrbitBody and KeplerOrbit
 * are plain values.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "render3d/kepler.h"
#include "render3d/orbit3d.h"
#include "game/lab_tick.h"

typedef struct LabOrbit3d {
    double      mu;                 /* the planet's pull (G x its mass), lab units^3 / s^2 */
    double      time, prev_time;    /* the lab's clock, seconds (prev_: last tick's, for smooth drawing) */
    KeplerOrbit ghost;              /* the body's orbit, placed by the clock */
    OrbitBody   body;               /* the same body stepped by Verlet */
    OrbitBody   craft;              /* the craft the controls push */
    double      worst_drift;        /* the farthest the body has been from its ghost (the tests read it) */
    float       craft_light;        /* how much sun reaches the craft, 0 .. 1 */
    int         push;               /* this tick's push: +1 prograde, -1 retrograde, 0 none */
    int         push_ticks;         /* ticks with a push (the tests read it) */
    int         shadow_ticks;       /* ticks the craft spent in the full shadow */
    int         penumbra_ticks;     /* ticks it spent in the soft edge */
    int         restarts;           /* times the craft struck the planet or flew off */
} LabOrbit3d;

/* Starts the lab: the body on its ghost's place, the craft on its circle. */
void lab_orbit3d_start(LabOrbit3d *s, Uint64 seed);

/* One tick: the clock moves; body and craft are stepped; FIRE and ALT push the craft. */
void lab_orbit3d_update(LabOrbit3d *s, const LabTick *t);

/* The shadow, the planet, the orbits, the body and its ghost, the craft, the words. */
void lab_orbit3d_draw(const LabOrbit3d *s, Renderer *r, float alpha, float time);

/* Pushes prograde for a second, then retrograde for a second, in turn. */
void lab_orbit3d_bot(const LabOrbit3d *s, Input *in, Uint64 tick);
