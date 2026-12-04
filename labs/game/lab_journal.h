/* =============================================================================
 * game/lab_journal.h: the JOURNAL lab: a journal of entries, its panel, and
 * its text round trip (systems/journal.h, ui/journal_draw.h)
 *
 * What it shows: things happen on a timer (an objective given, a moon
 * scanned, a person met, an objective done), each adding or completing an
 * entry of a journal; the journal is drawn as a panel with three tabs
 * (OBJECTIVES, DISCOVERIES, PEOPLE), a list newest first with unread dots
 * and the chosen entry's words. After the scripted events, scans go on
 * until the journal is full, then the oldest entries are dropped.
 *
 * Controls: LEFT / RIGHT (or A / D) the tabs, UP / DOWN (W / S, the wheel)
 * the entries, FIRE marks the chosen entry read, ALT writes the journal to
 * text and reads it back into a second journal, and shows the two match
 * (with the first lines of the text). The bot browses, reads and saves.
 *
 * The state is fixed-size plain data (two Journals, about 46 KB) with no
 * pointer it owns, as every lab's.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "systems/journal.h"
#include "ui/journal_draw.h"
#include "game/lab_tick.h"

/* Lines of the saved text shown under the panel, and their room. */
enum { LAB_JOURNAL_PREVIEW_LINES = 3, LAB_JOURNAL_PREVIEW_MAX = 72 };

typedef struct LabJournal {
    Journal     journal;      /* the one the events write */
    Journal     copy;         /* read back from the text by ALT */
    JournalView view;         /* the reader's place in the panel */
    float       next_event;   /* seconds until the next event */
    int         step;         /* events so far (the script's, then the scans) */
    float       wheel;        /* wheel notches not yet turned into rows */
    int         repeats;      /* adds of a key already there (left unchanged) */
    int         reads;        /* entries FIRE marked read */
    int         saves;        /* ALT presses */
    bool        match;        /* the last read-back journal equals the journal */
    bool        fits;         /* the last text fitted its buffer */
    int         bytes;        /* the last text's length */
    float       flash;        /* 1 just after a save, fading to 0 */
    char        preview[LAB_JOURNAL_PREVIEW_LINES][LAB_JOURNAL_PREVIEW_MAX];   /* the first lines of the newest entry in the saved text */
} LabJournal;

/* Starts the lab: an empty journal that drops its oldest when full, the
 * first event a second away. */
void lab_journal_start(LabJournal *s, Uint64 seed);

/* One tick: the timer's events, the controls (tabs, entries, read, save). */
void lab_journal_update(LabJournal *s, const LabTick *t);

/* The panel, a line of counts and the last save under it. */
void lab_journal_draw(const LabJournal *s, Renderer *r, float alpha, float time);

/* Walks the tabs and the entries, marks some read, saves now and then. */
void lab_journal_bot(const LabJournal *s, Input *in, Uint64 tick);
