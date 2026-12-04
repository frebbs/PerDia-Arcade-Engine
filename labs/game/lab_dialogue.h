/* =============================================================================
 * game/lab_dialogue.h: the DIALOGUE lab: the dialogue box over a scene
 *
 * What it shows: ui/dialogue.h. A small scene, written in the script format
 * (systems/script.h) as a C string in lab_dialogue.c, is played in the real
 * dialogue box at the bottom of the screen, over a simple scene of the two
 * speakers: the keeper (gold) and the pilot (cyan), each with a name and a
 * colour from the lab's own speaker table. The lines type out; a long one
 * pages by the font's wrap; a choice sets a flag and the scene branches on
 * it; a "sound" verb at the end of each lap is pushed as the lab's event;
 * then the scene goes back to its label at the top, so it loops for ever.
 * Above the box: the page being shown and the lap.
 *
 * Controls: FIRE (Space, a click) shows the rest of a page at once, then
 * turns the page or picks the option; up / down (W / S, the arrows, the
 * wheel) move the marker; the pointer over an option puts the marker there.
 *
 * The Script itself is about 150 KB of parsed, read-only data: it lives in
 * a static in lab_dialogue.c (parsed again from the same text at each
 * start, so it is the same bytes every time), not in this state. The state
 * holds the Dialogue (plain data) and the lab's own fields.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "ui/dialogue.h"
#include "game/lab_tick.h"

typedef struct LabDialogue {
    Dialogue dlg;       /* the box and the scene it plays (ui/dialogue.h) */
    int   held_y;       /* last tick's up / down (-1, 0, 1): a held key moves the marker once */
    float wheel;        /* wheel notches not yet turned into a marker move */
    int   presses;      /* FIRE presses while a line showed (the tests read them) */
    int   choices;      /* options picked */
    int   sounds;       /* the script's sounds pushed */
    int   max_page;     /* the furthest page seen of any line (0 = the first) */
    float flash;        /* 1 just after a sound, fading to 0 */
    bool  parsed;       /* the built-in script parsed (always, unless it was broken) */
} LabDialogue;

/* Parses the lab's script (once per start) and starts its scene in the box. */
void lab_dialogue_start(LabDialogue *s, Uint64 seed);

/* One tick: the controls become a DialogueInput and the box moves on. */
void lab_dialogue_update(LabDialogue *s, const LabTick *t);

/* The two speakers, the page and lap above the box, and the box. */
void lab_dialogue_draw(const LabDialogue *s, Renderer *r, float alpha, float time);

/* Presses FIRE now and then (often while a page still types: a skip), and
 * picks the options in turn (the first on even laps, the second on odd ones). */
void lab_dialogue_bot(const LabDialogue *s, Input *in, Uint64 tick);
