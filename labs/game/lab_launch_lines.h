/* =============================================================================
 * game/lab_launch_lines.h: the LAUNCH LINES lab (states/launch_lines.h)
 *
 * What it shows: the lines of numbers the launch screen prints under a
 * craft, and who chooses them. The launch screen is an engine screen of its
 * own (states/launch.c), so this lab draws the SAME builder's output in a
 * panel laid out like the screen's craft preview, for four sources:
 *   THE BENCH    the labs' own lines (GAME_LAUNCH_LINES: labs_launch_lines
 *                in game/ship.c), exactly what the labs' launch screen shows
 *   A HERO       a sample set a game without shots might write
 *   NO HOOK      the engine's default line of shot stats
 *   NONE         a hook that answers 0: the name and the line about it alone
 * FIRE goes to the next, ALT to the one before.
 *
 * The state is the chosen source and a flash; the lines are built again
 * every time the lab is drawn (pure text, no state), as the screen does.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

typedef struct LabLaunchLines {
    int   source;     /* which source of lines is shown (LAUNCH_SOURCE_* in the .c) */
    int   switches;   /* how many times FIRE or ALT changed it (the tests read it) */
    float flash;      /* 1 just after a switch, fading to 0 */
} LabLaunchLines;

/* Starts the lab on the labs' own lines. */
void lab_launch_lines_start(LabLaunchLines *s, Uint64 seed);

/* One tick: FIRE shows the next source, ALT the one before. */
void lab_launch_lines_update(LabLaunchLines *s, const LabTick *t);

/* The sources on the left, the craft panel with its lines on the right. */
void lab_launch_lines_draw(const LabLaunchLines *s, Renderer *r, float alpha, float time);

/* Taps FIRE now and then, and ALT once in a while. */
void lab_launch_lines_bot(const LabLaunchLines *s, Input *in, Uint64 tick);
