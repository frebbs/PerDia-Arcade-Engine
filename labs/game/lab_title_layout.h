/* =============================================================================
 * game/lab_title_layout.h: the TITLE LAYOUT lab
 *
 * What it shows: a title screen as a table of parts (ui/screen_layout.h,
 * ui/title_layout.h). The title is drawn small, in a frame, from a
 * ScreenLayout and a content made up here (as the STORY FRONT END lab makes
 * up a front menu): it is not the engine's title state, only its drawing.
 *   FIRE   the next layout: the default, then the three others
 *          (title_layout_left, _low, _poster)
 *   ALT    the next way of drawing the words: the display face in the scene
 *          (the arcade look), the round face with a gradient and a shadow,
 *          the real font crisp in the interface's layer
 *   the menu works in every layout: up / down (the arrows, W / S), the
 *   pointer on a row, Enter or a click to choose
 * The layouts that leave room have a GAME part: a shape the lab draws
 * itself, in the box the layout gives it, as a game's GAME_SCREEN_DRAW hook
 * would draw a model or a picture. Two layouts lie over a backdrop drawn in
 * code (ui/ui_backdrop.h), carried by their BACKDROP part: stars under the
 * left one, the grid under the poster.
 *
 * The state keeps only numbers (which layout, which words, the Menu): the
 * table is made again from them whenever it is needed, in the update (to
 * place the menu for the pointer) and in the draw. So the state has no
 * bytes the rules did not write, and two runs compare byte for byte.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "ui/menu.h"
#include "ui/screen_layout.h"
#include "game/lab_tick.h"

/* The layouts FIRE steps through, and the words ALT steps through. */
enum { LAB_TITLE_LAYOUTS = 4, LAB_TITLE_STYLES = 3 };

typedef struct LabTitleLayout {
    int   which;             /* the layout: 0 the default, 1 left, 2 low, 3 poster */
    int   style;             /* the words: 0 display in the scene, 1 round with a gradient, 2 the real font, crisp */
    Menu  menu;              /* the title's menu: its selection, its place (set from the layout every tick) */
    int   chosen;            /* the row last chosen (meaning nothing while 'choices' is 0) */
    int   choices;           /* how many times a row was chosen */
    int   steps;             /* how many times FIRE went to the next layout (the tests read it) */
    float flash;             /* 1 just after a choice, fading to 0 */
    float spin, prev_spin;   /* the GAME part's turn, radians (prev_: last tick's, for smooth drawing) */
} LabTitleLayout;

/* Starts the lab: the default layout, the arcade words, the first row. */
void lab_title_layout_start(LabTitleLayout *s, Uint64 seed);

/* One tick: FIRE and ALT step the layout and the words; the menu takes the
 * keys and the pointer. */
void lab_title_layout_update(LabTitleLayout *s, const LabTick *t);

/* The title in its frame, and a line saying which layout and words it is. */
void lab_title_layout_draw(const LabTitleLayout *s, Renderer *r, float alpha, float time);

/* Steps down the menu, and now and then to the next layout and words. */
void lab_title_layout_bot(const LabTitleLayout *s, Input *in, Uint64 tick);

/* The table the lab draws now, written into '*l' (out): the layout
 * 'which' in the words 'style', with the GAME part where there is room. */
void lab_title_layout_build(const LabTitleLayout *s, ScreenLayout *l);

/* Where a point of the framed title is on the real screen (the title is
 * drawn smaller): what a test needs to put the pointer on a row. */
Vec2 lab_title_layout_to_screen(Vec2 title_point);
