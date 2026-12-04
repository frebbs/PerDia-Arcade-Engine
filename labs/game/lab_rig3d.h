/* =============================================================================
 * game/lab_rig3d.h: the RIG 3D lab: four camera rigs round one craft, and
 * the interface's seam to the view
 *
 * What it shows: a small craft flies a slow figure of eight over a grid
 * with pillars. The camera is a rig (render3d/rig3d.h): FIRE (Space, a
 * click) steps through FIRST PERSON, THIRD PERSON, ORBIT and TOP, each
 * change a smooth blend; MOVE (WASD) and LOOK (the arrows) swing the
 * camera, the wheel changes its distance, ALT (Shift) switches the map
 * between north up and heading up. The rig's name is on the screen.
 *
 * It also shows render/uiview.h, the seam the interface asks the view
 * through: a small ring is drawn on the screen where each pillar's top is
 * projected (ui_view_project), and the pillar nearest the pointer is lit
 * and named (ui_view_pick_nearest3). Neither asks which camera drew the
 * world.
 *
 * The state is fixed size with no pointers and no padding (the rig is 504
 * bytes of doubles, floats and ints; eight 4-byte fields follow), so two
 * runs compare byte for byte.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "core/math.h"
#include "input/input.h"
#include "render/renderer.h"
#include "render3d/rig3d.h"
#include "game/lab_tick.h"

typedef struct LabRig3d {
    Rig3  rig;                 /* the camera: its kind, its looks, its pose now and a tick ago */
    Vec2  pointer;             /* the pointer, game units (the screen's middle until the mouse moves) */
    float clock, prev_clock;   /* seconds the craft has flown (prev_: last tick's, for smooth drawing) */
    int   hover;               /* the pillar whose top is nearest the pointer on the screen, -1: none */
    int   switches;            /* how many times FIRE changed the rig (the tests read it) */
    int   hovers;              /* how many ticks a pillar was under the pointer (the tests read it) */
    int   pointer_seen;        /* not 0 once the mouse has moved (an int: no padding) */
} LabRig3d;

/* Starts the lab: the craft at the start of its figure, the third-person rig behind it. */
void lab_rig3d_start(LabRig3d *s, Uint64 seed);

/* One tick: the craft flies on, FIRE changes the rig, MOVE / LOOK / the wheel swing it, the pointer picks a pillar. */
void lab_rig3d_update(LabRig3d *s, const LabTick *t);

/* The grid, the pillars and the craft through the rig's camera; the rings on the pillars' tops; the rig's name. */
void lab_rig3d_draw(const LabRig3d *s, Renderer *r, float alpha, float time);

/* Steps through the rigs, swings the look, turns the wheel and sweeps the pointer. */
void lab_rig3d_bot(const LabRig3d *s, Input *in, Uint64 tick);
