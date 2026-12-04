/* =============================================================================
 * game/lab_bake_text.h: the BAKE TEXT lab, a text file baked into the program
 *
 * What it shows: perdia_bake_text (CMakeLists.txt, tools/bake_text.cmake).
 * labs/data/bake_lab.txt is listed in labs/game.cmake's
 * PERDIA_GAME_BAKE_TEXT, so the BUILD turns it into a C array,
 * 'lab_bake_text' with its 'lab_bake_text_size' (the header
 * "baked/lab_bake_text.h" in the build folder). The lab never opens the
 * file: at its start it counts the array's bytes and lines and a checksum
 * of them, and it shows the text, quotes and backslashes as they are.
 * Edit the file and build again: the new words are on screen.
 *
 * Controls: FIRE scrolls on a page (back to the top after the end), ALT
 * scrolls back, the wheel a line at a time. The bot taps FIRE.
 *
 * The state holds no pointer: the text is the program's own static data,
 * and the lines are kept as offsets into it.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

enum { LAB_BAKE_MAX_LINES = 128 };   /* lines of the text the lab can show; more are counted, not shown */

typedef struct LabBakeText {
    int    size;                              /* the baked text's bytes (lab_bake_text_size) */
    Uint32 checksum;                          /* FNV-1a of those bytes, counted at the start */
    int    lines;                             /* its lines (the last one may have no '\n') */
    int    shown;                             /* of those, how many have an offset below (at most LAB_BAKE_MAX_LINES) */
    int    line_start[LAB_BAKE_MAX_LINES];    /* where each line starts: an offset into lab_bake_text */
    int    top;                               /* the line the view is scrolling to */
    float  scroll, prev_scroll;               /* the line at the top of the view, smoothly following 'top' */
    int    pages;                             /* how many times FIRE or ALT turned a page (the tests read it) */
} LabBakeText;

/* The checksum the lab shows: 32-bit FNV-1a of 'size' bytes at 'bytes'
 * (the tests count it again over the file on disk). */
Uint32 lab_bake_text_checksum(const char *bytes, size_t size);

/* Starts the lab: counts the baked text's bytes, lines and checksum. */
void lab_bake_text_start(LabBakeText *s, Uint64 seed);

/* One tick: FIRE, ALT and the wheel move 'top'; the view glides to it. */
void lab_bake_text_update(LabBakeText *s, const LabTick *t);

/* The text in a window of lines, its numbers under it and a line of help. */
void lab_bake_text_draw(const LabBakeText *s, Renderer *r, float alpha, float time);

/* Taps FIRE every two seconds. */
void lab_bake_text_bot(const LabBakeText *s, Input *in, Uint64 tick);
