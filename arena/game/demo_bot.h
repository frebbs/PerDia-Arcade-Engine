/* =============================================================================
 * game/demo_bot.h: a simple player made of code
 *
 * Holds fire and turns its gun on the nearest enemy, to the nearest of the
 * eight ways. The gun points the way he pushes and stays there when he lets
 * go, so the bot pushes for one tick to turn it and then stands and fires.
 * It never runs away, so it loses in the end: good enough to show the game
 * playing itself (the title's attract mode; Debug: PERDIA_SCENE=bot) and to
 * give the tests a player that exercises the rules. It only reads what a
 * player could see, and has no randomness of its own: the same World always
 * gets the same inputs.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Fills 'in' with this tick's presses for World 'w'. 'in' must be the same
 * struct every tick (it remembers what was held, to tell new presses). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
