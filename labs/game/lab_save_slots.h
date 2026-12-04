/* =============================================================================
 * game/lab_save_slots.h: the SAVE SLOTS lab (systems/slots.h)
 *
 * What it shows: a game's progress kept in save slots. On the left a tiny
 * world: a lamp (FIRE turns it on and off), a pile of coins (ALT adds one),
 * a door that opens at three coins, and the time played. On the right three
 * slot cards, each showing what its slot holds: its status (EMPTY, OK,
 * DAMAGED), its label, play time, stamp, its named values and how many
 * bytes of text it took; the newest is marked CONTINUE.
 *
 * Controls: the arrows LEFT / RIGHT pick a slot, UP saves the world into it,
 * DOWN loads it back; S clears it, D damages it (cuts its text in half, so
 * a load is refused and the world stays as it was). With the pointer: click
 * a card's SAVE, LOAD or CLEAR.
 *
 * NO FILES: a lab's rules are pure, so each slot here is the TEXT a slot's
 * file would hold, in a buffer in the lab's state: saving is slot_encode
 * into it, loading is slot_decode out of it. A game does the same through
 * save_slots_save / save_slots_load, which add the file (written atomically,
 * in the save folder) from its hooks between frames. The lab's tick count
 * stands in for the clock in 'saved_at'.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "systems/slots.h"
#include "game/lab_tick.h"

enum {
    LAB_SLOT_COUNT = 3,     /* the cards */
    LAB_SLOT_TEXT  = 1024,  /* bytes of text each slot may take (the lab's few values fit easily) */
};

/* Laid out with the 8-byte fields first and an even count of 4-byte ones,
 * so the struct has no padding (the labs test compares states byte for byte). */
typedef struct LabSaveSlots {
    Uint64      ticks;                   /* ticks since the start: the stand-in clock for saved_at */
    float       play_time;               /* the world's seconds played */
    int         lamp;                    /* the world: the lamp on (1) or off (0) */
    int         coins;                   /* coins in the pile */
    int         door;                    /* 1 once three coins are in */
    int         pick;                    /* the picked slot, 0 .. LAB_SLOT_COUNT-1 */
    int         saves, loads, refused;   /* counts (the tests read them) */
    int         flash_slot;              /* the card that flashes, and how: */
    int         flash_kind;              /* 0 save, 1 load, 2 refused or damaged, 3 cleared */
    float       flash;                   /* 1 just after, fading to 0 */
    float       prev_look_x, prev_look_y;   /* last tick's arrows, for presses */
    float       prev_move_x, prev_move_y;   /* last tick's WASD */
    int         text_len[LAB_SLOT_COUNT];   /* bytes of text in each slot (0: empty) */
    SlotSummary summary[LAB_SLOT_COUNT];    /* what each card shows */
    char        text[LAB_SLOT_COUNT][LAB_SLOT_TEXT];   /* each slot's text, as its file would hold */
} LabSaveSlots;

/* Starts the lab: the lamp off, no coins, every slot empty, slot 1 picked. */
void lab_save_slots_start(LabSaveSlots *s, Uint64 seed);

/* One tick: FIRE / ALT change the world; the arrows, S, D and clicks pick,
 * save, load, clear and damage slots (all in memory). */
void lab_save_slots_update(LabSaveSlots *s, const LabTick *t);

/* The world on the left, the three slot cards on the right, help underneath. */
void lab_save_slots_draw(const LabSaveSlots *s, Renderer *r, float alpha, float time);

/* Fills the three slots with different worlds, damages one, loads them back. */
void lab_save_slots_bot(const LabSaveSlots *s, Input *in, Uint64 tick);
