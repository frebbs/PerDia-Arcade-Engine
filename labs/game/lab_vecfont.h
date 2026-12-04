/* =============================================================================
 * game/lab_vecfont.h: the VECFONT lab, the vector font's every character
 *
 * What it shows: render/vecfont.h and render/font.h, on two pages that FIRE
 * switches between.
 *
 * THE FACES. Three columns, one for each face: DISPLAY (font_draw_text, the
 * engine's look, every glyph one width), READING (finer, proportional,
 * corners cut) and ROUND (proportional, true curves). Each column has a
 * chart of every printable ASCII character ('!' to '~') with each row's
 * baseline drawn so the descenders show, and below it the same paragraph of
 * mixed case and punctuation wrapped by vecfont_wrap into a box: the pointer
 * (in a box) or MOVE_X (A / D) sets the boxes' width, and the size slider
 * (drag it, the wheel, the up and down arrows or W / S) the letters' size.
 * The lines each face needs are counted.
 *
 * STYLED TEXT. One line in each face, once for each look a FontStyle
 * (render/font.h) gives: plain, bold, light, italic, a gradient, a shadow,
 * wide spacing, flat and glowing, and all of them at once. The size slider
 * works here too.
 *
 * The state's rules are lab_hello.h's: fixed size, no pointer it owns.
 * Every field is 4 bytes wide, so the struct has no padding and two runs
 * compare byte for byte.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "render/vecfont.h"
#include "game/lab_tick.h"

/* The most lines of a paragraph drawn (the rest are counted). */
enum { VECFONT_LAB_MAX_LINES = 64 };

typedef struct LabVecfont {
    float width, prev_width;           /* the paragraphs' wrapping width, screen units (prev_: last tick's) */
    float size, prev_size;             /* the paragraphs' cap height, screen units */
    int   page;                        /* 0: the faces, 1: styled text */
    int   switches;                    /* how many times FIRE turned the page */
    int   lines[VECFONT_FACE_COUNT];   /* the lines each face's paragraph needs at this width and size (vecfont_wrap) */
} LabVecfont;

/* Starts the lab: the faces' page, boxes as wide as their columns, a middle size. */
void lab_vecfont_start(LabVecfont *s, Uint64 seed);

/* One tick: the pointer or MOVE_X sets the width, the slider and the arrows
 * the size, FIRE the page; counts the lines each paragraph then needs. */
void lab_vecfont_update(LabVecfont *s, const LabTick *t);

/* The page: the three faces' charts and wrapped paragraphs, or the styled lines; and the size slider. */
void lab_vecfont_draw(const LabVecfont *s, Renderer *r, float alpha, float time);

/* Sweeps the width one way and the other, nudges the size, and turns the page now and then. */
void lab_vecfont_bot(const LabVecfont *s, Input *in, Uint64 tick);
