/* =============================================================================
 * game/demo_bot.h: the scripted player of the attract mode (and the tests)
 *
 * Fills an Input as a player would, from the World and the tick alone (it
 * keeps no state), so a demo replays the same every time.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* engine: this tick's input for the World 'w' ('in' keeps last tick's, for 'pressed'). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
