/* =============================================================================
 * game/lab_ui.h: the UI lab: the interface's pieces (ui/ui.h), every one
 *
 * What it shows: two panels made of the engine's interface pieces. On the
 * left the READING pieces (a heading, words, a note, values, a bar, key
 * prompts); on the right the ACTING ones (a button, a switch, a slider, a
 * stepper, a choice of a few on one row, a list), which change this lab's
 * numbers: the readout on the left follows. Use the pointer (move, click,
 * drag the slider, the wheel over it) or the keys (the arrows walk the
 * focus down and up and change the piece in focus; Enter or FIRE
 * confirms). ALT swaps the two styles the engine carries: the neon one and
 * the clean one. MOVE LEFT makes the interface a READOUT and live again
 * (ui_set_enabled): shown, with nothing to press. The prompts name the
 * keys those actions are bound to NOW (ui/ui_keys.h): rebind one in the
 * settings and the prompt follows.
 *
 * How it uses the two passes (ui/ui.h, "THE TICK AND THE FRAME"): the
 * pieces are one function, called from the update with the tick's input
 * (they act: nothing is drawn) and from the draw with the renderer (they
 * draw: nothing is acted on). That function only READS the lab's state:
 * what the acting pieces may change is one small struct (LabUiSet), and
 * each pass hands them a copy of it on the stack. The update keeps its
 * copy; the draw, which is handed the state as 'const', throws its away
 * (ui/ui.h, "STATE THE DRAW MUST NOT WRITE").
 *
 * The state's rules are lab_hello.h's: fixed size, no pointer it owns
 * (the Ui's renderer pointer is NULL between passes), zeroed before start.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "ui/ui.h"
#include "ui/ui_keys.h"
#include "game/lab_tick.h"

/* The views of the lab's choice, in the order of its segments. An enum, to
 * show how a piece that takes an 'int *' chooses one (lab_ui.c). */
typedef enum LabUiView {
    LAB_UI_VIEW_ORBIT,
    LAB_UI_VIEW_MAP,
    LAB_UI_VIEW_FIRST,
    LAB_UI_VIEWS,   /* how many there are */
} LabUiView;

/* What the acting pieces may change: all of it, in one plain struct, so a
 * pass can be handed a copy. */
typedef struct LabUiSet {
    int       pings;    /* how many times the button was pressed (the tests read it) */
    bool      assist;   /* the switch */
    float     thrust;   /* the slider, 0..1 */
    int       crew;     /* the stepper, 1..9 */
    LabUiView view;     /* the choice */
    int       target;   /* the list's chosen row */
} LabUiSet;

typedef struct LabUi {
    Ui         ui;       /* the interface's own state: the focus, the pointer, the style in use, live or not */
    UiKeyNames keys;     /* the names of the keys the actions are bound to, read every tick (ui/ui_keys.h) */
    LabUiSet   set;      /* what the acting pieces show and change */
    bool       clean;    /* the clean style is in use (false: the neon one) */
    float      fuel;     /* the bar: drains with the thrust, fills again when empty */
    int        changes;  /* how many ticks any acting piece returned true */
} LabUi;

/* Starts the lab: the neon style, half thrust, a crew of three, full fuel. */
void lab_ui_start(LabUi *s, Uint64 seed);

/* One tick: the pieces act on the tick's input; ALT swaps the style, MOVE
 * LEFT makes the interface a readout or live again; the fuel drains. */
void lab_ui_update(LabUi *s, const LabTick *t);

/* The two panels, and under them how many vertices they took. */
void lab_ui_draw(const LabUi *s, Renderer *r, float alpha, float time);

/* Walks the focus with the keys, confirms, moves the pointer over the
 * acting panel and clicks, drags the slider, swaps the style now and then,
 * and twice in a lap makes the interface a readout for a second or two. */
void lab_ui_bot(const LabUi *s, Input *in, Uint64 tick);
