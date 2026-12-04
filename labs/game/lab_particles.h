/* =============================================================================
 * game/lab_particles.h: the PARTICLES lab, particles inside a zoomed camera
 *
 * What it shows: render/renderer.h's renderer_push_scale / renderer_pop_scale,
 * the scales that NEST. A 2D world is drawn through a Camera
 * (render/camera.h) that zooms; particles (render/particle.h) burst in it,
 * and each particle is drawn at WORLD_SCALE round its own place with a
 * push inside the camera's zoom. A grid and a ring of reference squares
 * are drawn AFTER the particles, still inside the camera: they keep their
 * size and place at every zoom, because the particles put back the scale
 * they found. A second square drawn BEFORE the particles sits exactly
 * under the first.
 *
 * ALT shows the old way for comparison: after the particles the scale is
 * reset to 1 (what particles_draw used to leave), and everything drawn
 * after them loses the zoom: the grid jumps off the squares drawn before.
 *
 * Controls: W / S or the wheel zoom; A / D and the arrows move the camera;
 * FIRE (Space, left click) bursts particles where the pointer is.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/camera.h"
#include "render/particle.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

typedef struct LabParticles {
    ParticleSystem ps;        /* the bursts: a fixed pool (about 90 KB), drawn at WORLD_SCALE */
    Camera         cam;       /* the view: where it looks and how far it zooms */
    int            bursts;    /* how many bursts FIRE has made (the colour steps with it) */
    bool           old_way;   /* ALT: draw as before the fix (the scale reset after the particles) */
} LabParticles;

/* Starts the lab: the camera at the world's middle at life size, no particles. */
void lab_particles_start(LabParticles *s, Uint64 seed);

/* One tick: zoom and move the camera, burst on FIRE, ALT flips the old way, the particles fly. */
void lab_particles_update(LabParticles *s, const LabTick *t);

/* The world through the camera (particles, then the grid and squares after them), then the help. */
void lab_particles_draw(const LabParticles *s, Renderer *r, float alpha, float time);

/* Zooms in and out, drifts the camera, bursts round the reference squares, and shows the old way once. */
void lab_particles_bot(const LabParticles *s, Input *in, Uint64 tick);
