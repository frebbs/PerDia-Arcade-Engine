/* =============================================================================
 * game/lab_sphere3d.h: the SPHERES lab, lit spheres and rings
 *
 * What it shows: render3d/sphere3d.h. Four spheres of different looks (a
 * ringed giant with waving bands, a bare rock, a world with a thick
 * atmosphere, a glowing molten one) lit by one light that orbits them. The
 * camera turns round the giant with the arrows (and A / D, W / S) and
 * zooms with the wheel (a two-finger scroll on a trackpad), so the
 * terminator and the rings' split (the half behind the giant drawn before
 * it, the half in front after) can be seen from every side; zoomed all the
 * way in, the giant is drawn close by in 3D. FIRE moves the light on an
 * eighth of a turn.
 *
 * The state's rules (as every lab's): fixed size, no pointer it owns,
 * nothing from outside the LabTick in start or update.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

typedef struct LabSphere3d {
    float yaw, prev_yaw;        /* the camera's turn round the giant, radians (prev_: last tick's) */
    float pitch, prev_pitch;    /* how far it looks down on it */
    float dist, prev_dist;      /* its distance from the giant's centre */
    float light, prev_light;    /* the light's angle round its orbit */
    float turn, prev_turn;      /* the surfaces' turn about their poles */
    int   moves;                /* how many times FIRE moved the light (the tests read it) */
} LabSphere3d;

/* Starts the lab: the camera a little above the giant's rings, the light to one side. */
void lab_sphere3d_start(LabSphere3d *s, Uint64 seed);

/* One tick: the arrows turn the camera, the wheel zooms, FIRE moves the light. */
void lab_sphere3d_update(LabSphere3d *s, const LabTick *t);

/* The stars, the light, the four spheres far to near, and the help. */
void lab_sphere3d_draw(const LabSphere3d *s, Renderer *r, float alpha, float time);

/* Turns the camera round, tilts it, zooms all the way in and out, taps FIRE. */
void lab_sphere3d_bot(const LabSphere3d *s, Input *in, Uint64 tick);
