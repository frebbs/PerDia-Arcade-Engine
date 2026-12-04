/* =============================================================================
 * game/lab_screen_layout.h: the SCREEN LAYOUT lab
 *
 * What it shows: the engine's screens other than the title as tables of
 * parts (ui/screen_layout.h; each screen's default table and its own kinds
 * of part: states/screen_tables.h). A screen is drawn small, in a frame,
 * from its ScreenLayout and a content made up here: it is not the engine's
 * state, only its table.
 *   FIRE   the next screen: pause, settings, high scores, name entry, launch
 *   ALT    the default table (the screen as every game has had it), or one
 *          the lab changed, as a game's GAME_SCREEN_LAYOUT hook would:
 *          parts moved and resized, one removed, a PANEL added, words in
 *          another face or in the interface's layer, a backdrop drawn in
 *          code (ui/ui_backdrop.h)
 *   the menu, where the screen has one, works in both: up / down (the
 *   arrows, W / S), the pointer on a row, Enter or a click to choose
 * What only one screen has (the table of scores, the letters, the craft) is
 * a part of that screen's OWN KIND. The state that owns the screen draws it;
 * here the lab stands in for the state and draws a few made-up lines in
 * the BOX the table gives the part, with the box's corners marked, so a
 * moved or resized part is seen to take its drawing with it.
 *
 * The state keeps only numbers (which screen, which table, the Menu): the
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

/* The screens FIRE steps through. */
enum { LAB_SCREEN_LAYOUT_SCREENS = 5 };

typedef struct LabScreenLayout {
    int   which;      /* the screen: 0 pause, 1 settings, 2 high scores, 3 name entry, 4 launch */
    int   restyled;   /* 0: the engine's default table; 1: the lab's own (an int, not a bool: no padding byte in the state) */
    Menu  menu;       /* the screen's menu (no rows on a screen without one): its selection, its place */
    int   chosen;     /* the row last chosen (meaning nothing while 'choices' is 0) */
    int   choices;    /* how many times a row was chosen */
    int   steps;      /* how many times FIRE went to the next screen (the tests read it) */
} LabScreenLayout;

/* Starts the lab: the pause menu's default table. */
void lab_screen_layout_start(LabScreenLayout *s, Uint64 seed);

/* One tick: FIRE steps the screen, ALT switches the table; the menu takes
 * the keys and the pointer. */
void lab_screen_layout_update(LabScreenLayout *s, const LabTick *t);

/* The screen in its frame, and a line saying which screen and table it is. */
void lab_screen_layout_draw(const LabScreenLayout *s, Renderer *r, float alpha, float time);

/* Steps down the menu, and now and then to the next screen and the other table. */
void lab_screen_layout_bot(const LabScreenLayout *s, Input *in, Uint64 tick);

/* The table the lab draws now, written into '*l' (out): screen 'which',
 * the default or the lab's own. */
void lab_screen_layout_build(const LabScreenLayout *s, ScreenLayout *l);

/* How many rows screen 'which' has in its menu here (0: it has no menu). */
int lab_screen_layout_rows(int which);

/* Where a point of the framed screen is on the real screen (the screen is
 * drawn smaller): what a test needs to put the pointer on a row. */
Vec2 lab_screen_layout_to_screen(Vec2 screen_point);
