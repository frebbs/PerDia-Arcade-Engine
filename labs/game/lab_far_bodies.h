/* =============================================================================
 * game/lab_far_bodies.h: the FAR BODIES lab (render3d/farscale3d.h)
 *
 * What it shows: a planet of radius 600 million units, seen from forty of
 * its radii away, then flown in to skim low over its surface to its top;
 * a moon round it; and a ship close to the camera passing across the view
 * in front of both. FIRE turns the two fixes on and off:
 *   ON:  the bodies are drawn at most 50000 units away (farscale3_body: the
 *        same picture, from small numbers) and sorted by distance, a sphere by its
 *        outline (farscale3_sphere_key);
 *   OFF: drawn where they are and sorted by the depth of their centres along
 *        the view, the usual Painter3 key. Low over the planet its centre is
 *        below the camera (a depth about 0, less than the ship's), so the
 *        planet is drawn last and covers the ship.
 * The labels say which is on, the order the three were drawn in, and how
 * far away the planet is drawn. W / S fly in and out (the bot does).
 *
 * The state: fixed size, no pointers (game/lab_hello.h has the rules).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

typedef struct LabFarBodies {
    float path, prev_path;            /* 0: forty radii away .. 1: past the planet, low over it */
    float moon_turn, prev_moon_turn;  /* the moon's place on its orbit, radians */
    float ship_turn, prev_ship_turn;  /* the ship's swing across the view, radians */
    int   fixes;                      /* 1: compression and outline keys on; 0: off */
    int   toggles;                    /* how many times FIRE turned them (the tests read it) */
} LabFarBodies;

/* Starts the lab: far from the planet, the fixes on. */
void lab_far_bodies_start(LabFarBodies *s, Uint64 seed);

/* One tick: MOVE flies along the path, FIRE turns the fixes on or off, the
 * moon and the ship move on. */
void lab_far_bodies_update(LabFarBodies *s, const LabTick *t);

/* The planet, the moon and the ship in the order the painter gives, and the labels. */
void lab_far_bodies_draw(const LabFarBodies *s, Renderer *r, float alpha, float time);

/* Flies in and out along the whole path and turns the fixes on and off now and then. */
void lab_far_bodies_bot(const LabFarBodies *s, Input *in, Uint64 tick);
