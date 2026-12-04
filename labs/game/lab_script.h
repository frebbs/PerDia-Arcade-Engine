/* =============================================================================
 * game/lab_script.h: the SCRIPT lab: a scene of dialogue played from text
 *
 * What it shows: systems/script.h. A small scene, written in the script
 * format as a C string in lab_script.c, is parsed once and played: a guide
 * says lines, offers a choice that sets a flag, branches on the flag, uses
 * the lab's own verbs (a beep, a glow of a colour) and a goal (press ALT),
 * counts its laps in a second flag, and goes back to its label at the top,
 * so it loops for ever. On the left the scene as plain text (the line and
 * who says it, or the options with a cursor); on the right the script's
 * source with an arrow at the step being played; under them the flags and
 * the last commands the runner handed to the lab. (A dialogue box with
 * typing and paging is a separate feature, built on the same runner.)
 *
 * Controls: FIRE (Space, a click) turns the page or picks the option;
 * up / down (W / S, the arrows, the wheel, or the pointer over an option)
 * move the cursor; ALT (Shift, a right click) does the goal when the scene
 * waits for it.
 *
 * The Script itself is about 150 KB of parsed, read-only data: it lives in
 * a static in lab_script.c (parsed again from the same text at each start,
 * so it is the same bytes every time), not in this state. The state holds
 * only the run, the flags and the lab's own fields: plain data.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "systems/script.h"
#include "game/lab_tick.h"

enum { LAB_SCRIPT_LOG = 5 };   /* how many of the last commands the lab shows */

typedef struct LabScript {
    ScriptRun run;                       /* the scene being played (systems/script.h) */
    int   flags[SCRIPT_MAX_NAMES];       /* the scene's flags, owned here, handed to each update */
    ScriptCmd log[LAB_SCRIPT_LOG];       /* the last commands, newest at [0] */
    int   log_count;
    int   cursor;                        /* the option the cursor is on */
    int   held_y;                        /* last tick's up / down (-1, 0, 1): a held key moves the cursor once */
    float wheel;                         /* wheel notches not yet turned into a cursor move */
    int   glow;                          /* the colour the 'glow' verb set (an index into the lab's colours) */
    float flash;                         /* 1 just after a beep, fading to 0 */
    int   lines_said;                    /* how many lines were paged past (the tests read them) */
    int   choices_made;
    int   goals_done;
    int   beeps;
    bool  parsed;                        /* the built-in script parsed (always, unless it was broken) */
} LabScript;

/* Parses the lab's script (once per start) and starts its scene. */
void lab_script_start(LabScript *s, Uint64 seed);

/* One tick: the controls become a ScriptInput, the runner moves on, and
 * the commands it hands out are carried out (a beep is an event). */
void lab_script_update(LabScript *s, const LabTick *t);

/* The scene as text on the left, the source on the right, flags and log below. */
void lab_script_draw(const LabScript *s, Renderer *r, float alpha, float time);

/* Pages on, picks the options in turn (the first on even laps, the second
 * on odd ones) and presses ALT for the goal. */
void lab_script_bot(const LabScript *s, Input *in, Uint64 tick);
