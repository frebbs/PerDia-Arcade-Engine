/* =============================================================================
 * game/lab_synth.h: the SYNTH lab, a layer's delay and restrike (audio/sfx_internal.h)
 *
 * What it shows: three sounds of the labs' own (game/sfx.def), each beside
 * the same sound as it had to be written before a synthesiser layer could
 * start late ('delay') or strike its envelope again on each note
 * ('restrike'): a ding-dong, a bell rung three times, a blip and its echo.
 * Each sound's waveform is drawn (its loudest sample in each sliver of
 * time), so the second strike can be SEEN as well as heard: the top panel
 * is the sound, the bottom one the sound before. The arrows (or W / S, or a
 * click on a row) pick one; FIRE plays it, ALT plays the before; a cursor
 * runs along the waveform being heard.
 *
 * The waveforms are rendered once, when the lab starts, with sfx_render
 * (audio/sfx.h: into a buffer of the lab's, no allocation), and kept as
 * columns of peaks in the state. The sounds are played by events
 * (EVT_LAB_SOUND, its value the SfxId: game/game_info.h).
 *
 * Example (from labs/game/lab_synth.c: FIRE plays the picked sound):
 *     lab_emit(t, EVT_LAB_SOUND, (int)EXAMPLES[s->pick].with, PAN_X);
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

enum {
    LAB_SYNTH_EXAMPLES = 3,     /* the pairs of sounds the lab shows */
    LAB_SYNTH_COLUMNS  = 260,   /* slivers of time in a drawn waveform */
};

/* Which of a pair: the sound with the new field, or the sound before it. */
enum { LAB_SYNTH_WITH, LAB_SYNTH_BEFORE, LAB_SYNTH_KINDS };

typedef struct LabSynth {
    /* Each sound's waveform: the loudest sample (0..1) in each column of
     * LAB_SYNTH_COLUMNS, over the lab's fixed time scale. [example][kind][column]. */
    float peaks[LAB_SYNTH_EXAMPLES][LAB_SYNTH_KINDS][LAB_SYNTH_COLUMNS];
    float seconds[LAB_SYNTH_EXAMPLES][LAB_SYNTH_KINDS];   /* each sound's length */
    int   pick;            /* the example picked, 0..LAB_SYNTH_EXAMPLES-1 */
    int   playing;         /* 0: none; 1 + LAB_SYNTH_WITH or 1 + LAB_SYNTH_BEFORE: the one sounding */
    float play_time;       /* seconds since it started */
    float prev_step;       /* last tick's pick axis (-1..1): a pick moves once per push */
    int   plays;           /* how many sounds FIRE and ALT played (the tests read it) */
} LabSynth;

/* Starts the lab: renders every example's two waveforms, picks the first. */
void lab_synth_start(LabSynth *s, Uint64 seed);

/* One tick: a push of the arrows (or a click on a row) picks, FIRE / ALT play. */
void lab_synth_update(LabSynth *s, const LabTick *t);

/* The list on the left, the two waveforms on the right, a line of help. */
void lab_synth_draw(const LabSynth *s, Renderer *r, float alpha, float time);

/* Picks the next example now and then, plays it, then its before. */
void lab_synth_bot(const LabSynth *s, Input *in, Uint64 tick);
