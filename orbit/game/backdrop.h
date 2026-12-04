/* =============================================================================
 * game/backdrop.h: what moves behind the menus
 *
 * The title screens show the station turning in front of the gas giant,
 * seen from a camera that circles it slowly (and rolls a little), with a
 * fighter flying a circuit round it. Everything is a pure function of the
 * menu clock: no state, the same at any frame rate. The other menu screens
 * get the stars alone.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "render/renderer.h"
#include "render/art.h"

/* The stars, for menu tick 'tick' (60 per second) between it and the next
 * ('alpha'), at 'strength' (0..1). 'lights' is not used here. */
void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights);

/* The title screens' scene: the planet, the station and a fighter. */
void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha);
