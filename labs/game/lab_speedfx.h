/* =============================================================================
 * game/lab_speedfx.h: the SPEED FX lab: a wider view at speed, a jump tunnel
 *
 * What it shows: render3d/speedfx3d.h. A ship flies north through a field
 * of markers, seen from behind. W and S open and close the throttle: as the
 * speed rises the view widens (speedfx3_fov, eased tick by tick through a
 * SpeedFx3Fov) and the dust round the eye (render3d/sky3d.h's
 * sky3_draw_dust) streaks longer. A and D slide the ship sideways, banking.
 * FIRE starts a jump: the drive spools up (speedfx3_draw_spool), then the
 * tunnel carries the ship away (speedfx3_draw_jump, the view kicking wider),
 * and it drops out in a flash among new markers, slowed down.
 *
 * The state is a few numbers: no list of markers is kept. Each marker is
 * hashed from its cell of a grid laid over the plane, so the field is the
 * same every time the ship passes. The ship's distance north wraps round
 * every 1024 cells (and 'cell0' counts on), so it never grows past where a
 * float stays precise.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "render3d/speedfx3d.h"
#include "game/lab_tick.h"

typedef struct LabSpeedfx {
    float       z, prev_z;         /* the ship's distance north within the field, metres (prev_: last tick's) */
    float       x, prev_x;         /* its place east of the field's middle, metres */
    float       bank, prev_bank;   /* its bank, radians (positive: right wing down) */
    float       slide;             /* its speed east, metres a second */
    float       speed;             /* its speed north, metres a second */
    float       throttle;          /* 0..1: W opens it, S closes it */
    SpeedFx3Fov fov;               /* the view, eased after what the speed wants */
    int         phase;             /* cruising, spooling, in the tunnel, arriving (lab_speedfx.c) */
    float       phase_time;        /* seconds into the phase */
    float       flash;             /* 1 as the ship arrives, fading to 0 */
    Uint32      cell0;             /* the field's cell row at z = 0 (counts on as z wraps, and at every jump; unsigned, so it wraps round defined) */
    int         jumps;             /* jumps made (the tests read it) */
} LabSpeedfx;

/* Starts the lab: the ship cruising slowly, the view at its narrowest. */
void lab_speedfx_start(LabSpeedfx *s, Uint64 seed);

/* One tick: the throttle and the speed, the slide, the view, the jump's phases. */
void lab_speedfx_update(LabSpeedfx *s, const LabTick *t);

/* The stars, the markers, the dust, the ship, the spool or the tunnel, and the numbers. */
void lab_speedfx_draw(const LabSpeedfx *s, Renderer *r, float alpha, float time);

/* Opens the throttle, slides, jumps, then closes the throttle, over and over. */
void lab_speedfx_bot(const LabSpeedfx *s, Input *in, Uint64 tick);
