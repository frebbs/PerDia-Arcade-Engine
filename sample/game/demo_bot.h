/* =============================================================================
 * game/demo_bot.h: a simple player made of code
 *
 * Holds fire and steers under the lowest pod (the most urgent one). It
 * never dodges, so it loses in the end: good enough to show the game playing
 * itself (the title's attract mode; Debug: PERDIA_SCENE=bot) and to give the
 * tests a player that exercises the rules. It only reads what a player
 * could see, and has no randomness of its own: the same World always gets
 * the same inputs.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Fills 'in' with this tick's presses for World 'w'. 'in' must be the same
 * struct every tick (it remembers what was held, to tell new presses). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
