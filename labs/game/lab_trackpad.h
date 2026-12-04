/* =============================================================================
 * game/lab_trackpad.h: the TRACKPAD lab: what scrolling and pinching read
 *
 * What it shows: the input's trackpad readings (input/input.h), on a
 * map you move round with them, and raw beside it.
 *   On the left, a map (a grid and a few landmarks). Two fingers swiped up,
 *   down, left or right pan it: Input.wheel and Input.wheel_x, fractions of
 *   a notch per tick, both at once on a diagonal. A pinch zooms it:
 *   Input.pinch, the log of the zoom the fingers ask for, so the lab does
 *   'zoom *= expf(pinch)'. With no trackpad: ALT (Shift, the right button)
 *   and the wheel zoom, WASD pans, the up and down arrows zoom, FIRE puts
 *   the map back where it started.
 *   On the right, the three readings as bars (this tick's value, centred on
 *   0), a trace of the last two seconds of each, its total since the lab
 *   opened, and six lamps: which mouse binding (WHEEL UP / DOWN / LEFT /
 *   RIGHT, PINCH OPEN / CLOSE) this tick's gesture would press in a game
 *   that bound one to an action.
 * The bot swipes each way in turn, pinches open and closed, and zooms with
 * the wheel, by writing the readings into the Input the way the engine
 * would after a gesture.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

/* The readings the lab records, in the order the bars are drawn. */
enum { TRACKPAD_WHEEL_Y, TRACKPAD_WHEEL_X, TRACKPAD_PINCH, TRACKPAD_READINGS };
/* Ticks of trace kept per reading (two seconds at 60 ticks a second). */
enum { TRACKPAD_HISTORY = 120 };
/* The lamps: one per trackpad binding, INPUT_MOUSE_WHEEL_UP onwards. */
enum { TRACKPAD_LAMPS = INPUT_MOUSE_BINDINGS - INPUT_MOUSE_WHEEL_UP };

typedef struct LabTrackpad {
    float cam_x, cam_y;               /* the map point at the panel's middle, map units */
    float prev_cam_x, prev_cam_y;     /* last tick's (for smooth drawing) */
    float zoom, prev_zoom;            /* screen units per map unit */
    float now[TRACKPAD_READINGS];     /* this tick's wheel, wheel_x and pinch, as read */
    float total[TRACKPAD_READINGS];   /* all of each since the lab opened */
    float history[TRACKPAD_READINGS][TRACKPAD_HISTORY];   /* the trace: a ring, oldest at 'head' */
    int   head;                       /* the next history slot to write */
    float lamp[TRACKPAD_LAMPS];       /* 1 on a tick its binding would press, fading to 0 */
    int   resets;                     /* how many times FIRE put the map back (the tests read it) */
} LabTrackpad;

/* Starts the lab: the map's origin in the middle, the first zoom. */
void lab_trackpad_start(LabTrackpad *s, Uint64 seed);

/* One tick: records the readings, pans and zooms the map, lights the lamps. */
void lab_trackpad_update(LabTrackpad *s, const LabTick *t);

/* The map on the left; the bars, traces and lamps on the right; help below. */
void lab_trackpad_draw(const LabTrackpad *s, Renderer *r, float alpha, float time);

/* Swipes each way, pinches open and closed, zooms with ALT and the wheel. */
void lab_trackpad_bot(const LabTrackpad *s, Input *in, Uint64 tick);
