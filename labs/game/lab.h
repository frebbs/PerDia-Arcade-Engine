/* =============================================================================
 * game/lab.h: the labs as one list: their ids, their states, and one call
 * for each thing a lab does
 *
 * PerDia Labs is one program holding many small "labs", one per engine
 * feature, so each feature can be seen, played and tested on its own. The
 * list is game/labs.def; everything here is MADE from it with X-macros, so
 * adding a lab never touches this file or game/lab.c:
 *   - LabId: LAB_HELLO, ..., LAB_COUNT (an enum, one value per line);
 *   - LabState: a UNION of every lab's state. A union holds ONE of its
 *     members at a time and is as big as the biggest, so the World keeps
 *     whichever lab is open in one fixed block, with no malloc;
 *   - lab_start / lab_update / lab_draw / lab_bot: a 'switch' on the id
 *     that calls lab_<name>_start / _update / _draw / _bot.
 *
 * THE RECIPE for a new lab (docs/guide/09-engine-work.md, "An engine
 * feature's lab"): game/lab_<name>.h and .c copied from lab_hello, one LAB
 * line in game/labs.def, one #include in game/lab_headers.h, one line in
 * game.cmake's sources.
 *
 * A lab's state is plain fixed-size data that owns no pointer (it may be
 * copied, compared byte for byte, or zeroed). Its start and update are
 * pure (the same seed and inputs give the same bytes); its draw only reads.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"
#include "game/lab_headers.h"

/* One id per lab, in the list's order. */
typedef enum LabId {
#define LAB(ID, name, Type, title, line) LAB_##ID,
#include "game/labs.def"
#undef LAB
    LAB_COUNT
} LabId;

/* The state of the open lab: one member per lab, named as the lab. Only
 * the member of the open lab means anything; lab_start zeroes the whole
 * union first, so every lab starts from zeroes. */
typedef union LabState {
#define LAB(ID, name, Type, title, line) Type name;
#include "game/labs.def"
#undef LAB
} LabState;

/* What the screens say about a lab. The strings are string literals:
 * they live for the whole run, never free them. */
typedef struct LabInfo {
    const char *name;    /* "hello": the file names and PERDIA_LAB=<name> */
    const char *title;   /* "HELLO": the header strip and the list */
    const char *line;    /* one line about it */
} LabInfo;

/* The row of the lab at 'index' in the list (a LabId, or a list row's
 * number: an int, so a loop over the rows needs no cast to the enum; an
 * index out of range gives the first lab's). */
const LabInfo *lab_info(int index);

/* The lab called 'name' (as in labs.def, "hello"), or LAB_COUNT if none is. */
LabId lab_find(const char *name);

/* The lab 'step' places on from 'id' (1: the next, -1: the one before),
 * wrapping round the ends of the list. */
LabId lab_step(LabId id, int step);

/* Calls the function the lab left behind (lab_on_leave), if any, then
 * zeroes '*s' and starts lab 'id' in it from 'seed'. */
void lab_start(LabId id, LabState *s, Uint64 seed);

/* A lab's function that releases what it made outside its state (threads,
 * a queue: things that are not GPU objects; those go to lab_gpu_on_release). */
typedef void (*LabLeave)(void);

/* Asks for 'leave' to be called when the open lab is left: by the next
 * lab_start (another lab opened, or this one started again) and by the
 * program's end (labs_gpu_shutdown calls lab_leave). One function at a
 * time, the open lab's: a second call replaces the first. */
void lab_on_leave(LabLeave leave);

/* Calls the function given to lab_on_leave, once, and forgets it. */
void lab_leave(void);

/* One fixed tick of lab 'id' (see game/lab_tick.h). */
void lab_update(LabId id, LabState *s, const LabTick *t);

/* Draws lab 'id' in the 1920 x 1080 screen's units (or through a 3D view of
 * its own): 'alpha' (0..1) is how far the frame is between the last tick
 * and the next, 'time' the lab's clock in seconds. Only reads '*s'. */
void lab_draw(LabId id, const LabState *s, Renderer *r, float alpha, float time);

/* The lab's bot: sets this tick's controls in 'in' (down[], axis[], the
 * mouse) as a player of that lab would. Called between lab_input_begin and
 * lab_input_end, which clear the controls and work out the new presses. */
void lab_bot(LabId id, const LabState *s, Input *in, Uint64 tick);

/* The two halves round lab_bot for a scripted player (game/demo_bot.c, the
 * tests): begin remembers what was held and lets go of everything (the
 * pointer too: no place, not seen, not moved, no button, so a bot that
 * points sets the pointer every tick); end works out which actions were newly pressed and fills move_x / move_y
 * from the first two axes, as input_update does for a real player. */
void lab_input_begin(Input *in);
void lab_input_end(Input *in);
