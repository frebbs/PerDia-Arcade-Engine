/* =============================================================================
 * game/lab_sdffont.h: the SDF FONT lab: the real font beside the vector font
 *
 * What it shows: render/sdffont.h, Inter baked into a distance-field atlas.
 * Three columns of the same word at cap heights from 12 to 96 units: Inter
 * Regular, Inter SemiBold, and the vector font's display face for
 * comparison (same call, same place, same meaning of 'size'). Under them a
 * line of kerned pairs and Latin-1 letters, then one number that changes
 * every tick, drawn three times: with SDFFONT_TABULAR (its digits keep
 * their columns and the line under it its length), without (it jitters),
 * and in the vector font. The atlas itself is shown at the right. FIRE
 * holds the number still.
 *
 * The state is the number alone; the font's textures are drawing state and
 * live in the .c file (game/lab_gpu.h says why).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

typedef struct LabSdffont {
    Uint32 count;     /* the number shown, in hundredths: it grows every tick */
    int    held;      /* 1 while FIRE has stopped the count (an int: the tests compare bytes) */
    int    presses;   /* how many times FIRE held or let go */
} LabSdffont;

/* Starts the lab: the number at its first value, counting. */
void lab_sdffont_start(LabSdffont *s, Uint64 seed);

/* One tick: the number grows unless held; FIRE holds it or lets it go. */
void lab_sdffont_update(LabSdffont *s, const LabTick *t);

/* The three columns of sizes, the sample line, the three numbers and the atlas. */
void lab_sdffont_draw(const LabSdffont *s, Renderer *r, float alpha, float time);

/* Taps FIRE now and then, so the number is seen both running and still. */
void lab_sdffont_bot(const LabSdffont *s, Input *in, Uint64 tick);
