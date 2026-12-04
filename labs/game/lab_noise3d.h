/* =============================================================================
 * game/lab_noise3d.h: the NOISE 3D lab (core/noise3d.h)
 *
 * What it shows: a flat slice through a 3D noise field, drawn as a coarse
 * grid of coloured cells (dark for low, bright for high), the slice sliding
 * slowly through the third axis so the hills and hollows swell, shrink and
 * merge as it passes through them. FIRE switches the field: the plain
 * noise (one octave: soft blobs), fBm (six octaves: ragged land) and
 * ridged (six octaves folded into crests: mountain chains).
 *
 * Copied from lab_hello (the template). The state is three numbers and
 * the seed; the field itself is never stored: draw asks noise3d for each
 * cell every frame, which is the point of a pure noise function.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

/* Which field the lab shows; FIRE steps through them in this order. */
typedef enum LabNoise3dMode {
    LAB_NOISE3D_PLAIN,   /* noise3d: one octave */
    LAB_NOISE3D_FBM,     /* noise3d_fbm */
    LAB_NOISE3D_RIDGED,  /* noise3d_ridged */
    LAB_NOISE3D_MODES
} LabNoise3dMode;

typedef struct LabNoise3d {
    Uint64 seed;           /* the field's seed, from the lab's */
    double z, prev_z;      /* the slice's place on the third axis, in the noise's units (prev_: last tick's) */
    int    mode;           /* a LabNoise3dMode */
    int    presses;        /* how many times FIRE switched the field (the tests may read it) */
} LabNoise3d;

/* Starts the lab: the plain noise, the slice at 0, the field seeded from 'seed'. */
void lab_noise3d_start(LabNoise3d *s, Uint64 seed);

/* One tick: the slice moves on through the field; FIRE switches the field. */
void lab_noise3d_update(LabNoise3d *s, const LabTick *t);

/* The grid of cells, coloured by the field on the slice, and a line of help. */
void lab_noise3d_draw(const LabNoise3d *s, Renderer *r, float alpha, float time);

/* Taps FIRE every few seconds, so the demo shows all three fields. */
void lab_noise3d_bot(const LabNoise3d *s, Input *in, Uint64 tick);
