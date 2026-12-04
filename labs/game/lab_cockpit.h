/* =============================================================================
 * game/lab_cockpit.h: the COCKPIT lab: a canopy frame and dash gauges in flight
 *
 * What it shows: ui/cockpit.h. A craft flies through a field of markers over
 * a floor grid, seen from its cockpit (render3d/chase3d.h's rigid eye). The
 * arrows roll it (a bank turns it) and pitch its nose; W and S open and
 * close the throttle. The canopy frame and the gauges are drawn over the
 * world: the speed tape, the throttle bar and the attitude ball follow the
 * flight, and the frame SWAYS against the world: it leans with the roll's
 * rate and dips with the pitch's (a head that lags the craft), and rumbles
 * a little at a high throttle. FIRE steps through three looks (styles):
 * a fighter's, a shuttle's heavy frame, a racer's thin one.
 *
 * The field is not stored: each marker is hashed from its cell of a grid
 * laid over the plane, and the grid repeats every 1024 cells. The craft's
 * place wraps round at that size (and the eye with it), so it never grows
 * past where a float stays precise.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "render3d/chase3d.h"
#include "game/lab_tick.h"

typedef struct LabCockpit {
    Vec3   pos, prev_pos;        /* the craft, metres (prev_: last tick's, for smooth drawing) */
    float  yaw, pitch, roll;     /* its turn, radians (render3d/orient3d.h's signs: pitch positive nose down, roll positive right) */
    float  roll_rate, pitch_rate;/* radians a second, eased after the arrows */
    float  throttle;             /* 0..1: W opens it, S closes it */
    float  speed;                /* metres a second, eased after the throttle */
    float  sway, prev_sway;      /* the frame's lean (CockpitPose.roll), radians */
    float  dip, prev_dip;        /* its drop (CockpitPose.offset.y), screen units */
    Chase3 eye;                  /* the cockpit eye: rigid, on the craft */
    int    style;                /* which look: 0 fighter, 1 shuttle, 2 racer */
    int    presses;              /* how many times FIRE changed it (the tests read it) */
} LabCockpit;

/* Starts the lab: level flight at a slow cruise, the fighter's look. */
void lab_cockpit_start(LabCockpit *s, Uint64 seed);

/* One tick: the throttle and the speed, the roll and the pitch, the turn, the frame's sway, FIRE. */
void lab_cockpit_update(LabCockpit *s, const LabTick *t);

/* The stars, the floor, the markers, then the canopy frame and the gauges, and the help. */
void lab_cockpit_draw(const LabCockpit *s, Renderer *r, float alpha, float time);

/* Opens the throttle, rolls one way and the other, pitches a little, changes the look now and then. */
void lab_cockpit_bot(const LabCockpit *s, Input *in, Uint64 tick);
