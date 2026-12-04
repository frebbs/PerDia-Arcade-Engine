/* =============================================================================
 * game/lab_kepler.h: the KEPLER lab: orbits from the clock (render3d/kepler.h)
 *
 * What it shows: a small star system seen in 3D. A star; planets on
 * circles and ellipses, two of them with moons; a comet on a long thin
 * ellipse; every orbit drawn as a ring (kepler_draw_orbit). Every body's
 * place is worked out from the lab's clock alone (kepler_position), so the
 * time can run slow or many times fast and nothing drifts.
 *
 * FIRE launches a PROBE towards a body. It is the one thing
 * here that is moved step by step: each step it is pulled by every gravity
 * well it is inside (kepler_well_pull), so it falls round the star and is
 * flung about by the planets it passes. The innermost well it is in
 * (kepler_well_find) is named on the screen and drawn round its body.
 *
 * Controls: MOVE_Y (W / S) or the wheel: the time's speed; LOOK (the
 * arrows): turn the camera round the star; MOVE_X (A / D): nearer and
 * farther; FIRE: launch a probe. The bot turns the camera, changes the
 * time's speed and launches probes.
 *
 * The state is fixed size and owns no pointer: the orbits are copied in at
 * the start (KeplerOrbit is all doubles), the probe's trail is a ring of
 * places with a count.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "render3d/kepler.h"
#include "game/lab_tick.h"

/* The bodies of the lab's system (the star first, a parent before its moons). */
enum { LAB_KEPLER_BODIES = 8, LAB_KEPLER_TRAIL = 64 };

typedef struct LabKepler {
    KeplerOrbit orbits[LAB_KEPLER_BODIES];   /* each body's orbit round its parent, built at the start */
    double sim_time, prev_sim_time;          /* the system's clock, seconds (prev_: last tick's, for smooth drawing) */
    double speed_log2;                       /* the time's speed as a power of 2: 0 = real time, 3 = eight times */
    float  cam_yaw, prev_cam_yaw;            /* the camera's turn round the star, radians */
    float  cam_pitch, prev_cam_pitch;        /* how far it looks down */
    float  cam_dist, prev_cam_dist;          /* its distance from the star */
    DVec3 probe, prev_probe;           /* the probe's place */
    DVec3 probe_vel;                   /* its velocity, units a second of the system's clock */
    double probe_age;                        /* system seconds since it was launched */
    DVec3 trail[LAB_KEPLER_TRAIL];     /* where it has been: a ring, the newest at trail_head - 1 */
    double trail_timer;                      /* system seconds since the last trail point */
    int    trail_head, trail_count;
    int    probe_well;                       /* the body whose well holds it (-1: none) */
    int    launches;                         /* probes launched (the tests read it) */
    int    well_changes;                     /* how many times the probe's well changed */
    int    well_visits;                      /* how many times a probe fell into a planet's or moon's well */
    bool   probe_active;
} LabKepler;

/* Starts the lab: the orbits built from the bodies' table, the clock at 0. */
void lab_kepler_start(LabKepler *s, Uint64 seed);

/* One tick: the clock moves at its speed, the camera turns, a probe falls. */
void lab_kepler_update(LabKepler *s, const LabTick *t);

/* The rings, the bodies far to near, the probe and its well, the words. */
void lab_kepler_draw(const LabKepler *s, Renderer *r, float alpha, float time);

/* Turns the camera, swings the time's speed up and down, launches probes. */
void lab_kepler_bot(const LabKepler *s, Input *in, Uint64 tick);
