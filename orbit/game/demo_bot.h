/* =============================================================================
 * game/demo_bot.h: a pilot made of code
 *
 * Flies the fighter as a player would, through the same Input: it turns the
 * nose with the LOOK axes towards a point ahead of its target (bombers
 * first, then the rest), keeps its wings level with the roll, thrusts when
 * far and brakes when close, fires when the nose is on, and flies the
 * cells it carries through the dock. It reads only what a player could see
 * and has no randomness of its own: the same World always gets the same
 * inputs. It plays the title's attract mode (Debug: PERDIA_SCENE=bot) and
 * gives the tests a player that exercises the rules.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* Fills 'in' with this tick's controls for World 'w'. 'in' must be the
 * same struct every tick (it remembers what was held, to tell new presses). */
void demo_bot_input(const World *w, Input *in, Uint64 tick);
