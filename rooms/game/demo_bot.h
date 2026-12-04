/* =============================================================================
 * game/demo_bot.h: a simple player made of code
 *
 * It plays with the MOUSE, as a person might: it keeps the pointer on the
 * nearest crawler (so the hero faces it), holds FIRE while that crawler is
 * in plain sight, and when none is, clicks on the nearest one so the hero
 * walks to it round the walls. It never runs away, so it loses in the end:
 * good enough to show the game playing itself and to give the tests a
 * player. It only reads what a player could see, and has no randomness of
 * its own: the same World always gets the same inputs.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Fills 'in' with this tick's presses for World 'w'. 'in' must be the same
 * struct every tick (it remembers what was held, to tell new presses). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
