/* =============================================================================
 * game/lab_pointer_stick.h: the POINTER STICK lab (input/pointer_stick.h,
 * and switching mouse-look on and off while running: GAME_MOUSE_LOOK_ON)
 *
 * What it shows: steering by the pointer's PLACE, as a joystick's tilt. A
 * star field scrolls as a craft at the screen's middle turns; the pointer
 * is a reticle, and how far it sits from the middle sets how fast the
 * field turns. Two rings round the middle mark the dead zone (no turn
 * inside) and the reach (a full turn from there out); a line joins the
 * middle to the reticle. The two outputs (-1..1) are printed, and a graph
 * in the corner draws the response curve with the pointer's place on it.
 *   - moving the pointer (a trackpad: the finger rests to hold a turn)
 *     steers; MOVE (WASD) adds to it, as keys add to a game's stick;
 *   - FIRE steps the curve (1, 1.5, 2, 3: straight to gentle near the middle);
 *   - ALT switches to MOUSE-LOOK and back, live: the pointer is captured
 *     and its MOTION turns instead (a swipe turns once), the way a
 *     mouse-look game reads it.
 * The bot moves the pointer in a figure eight, steps the curve now and
 * then, and spends part of each round in mouse-look.
 *
 * State rules (game/lab_hello.h): fixed size, no owned pointer; the stars
 * are made once from the seed in start.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "core/math.h"
#include "game/lab_tick.h"

enum { LAB_POINTER_STICK_STARS = 120 };

typedef struct LabPointerStick {
    float star_x[LAB_POINTER_STICK_STARS];     /* each star's place on a 1920 x 1080 sheet that wraps */
    float star_y[LAB_POINTER_STICK_STARS];
    float star_depth[LAB_POINTER_STICK_STARS]; /* 0.25..1: near stars move faster and shine brighter */
    float scroll_x, scroll_y;                  /* how far the view has turned, screen units (wrapped) */
    float prev_scroll_x, prev_scroll_y;        /* last tick's, for smooth drawing */
    Vec2  steer;                               /* this tick's output, -1..1 each */
    Vec2  stick;                               /* the pointer stick's part of it (before MOVE) */
    Vec2  pointer;                             /* the pointer's place this tick, screen units */
    float bank, prev_bank;                     /* the craft's lean, following steer.x */
    int   curve;                               /* which of the lab's curves (FIRE steps it) */
    bool  mouse_look;                          /* true: the pointer is captured, its motion turns */
    bool  seen;                                /* the pointer has moved since the lab opened */
    int   switches;                            /* how many times ALT switched the mode (the tests read it) */
} LabPointerStick;

/* Makes the stars from 'seed'; the pointer stick, the first curve. */
void lab_pointer_stick_start(LabPointerStick *s, Uint64 seed);

/* One tick: ALT switches the mode, FIRE the curve; the steer from the
 * pointer's place (or its motion), plus MOVE; the view turns by it. */
void lab_pointer_stick_update(LabPointerStick *s, const LabTick *t);

/* The stars, the rings, the reticle and its line, the craft, the outputs
 * and the response graph. */
void lab_pointer_stick_draw(const LabPointerStick *s, Renderer *r, float alpha, float time);

/* Moves the pointer in a figure eight (in mouse-look: the same path's
 * motion), taps FIRE now and then and spends a part of each round in
 * mouse-look. */
void lab_pointer_stick_bot(const LabPointerStick *s, Input *in, Uint64 tick);
