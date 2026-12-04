/* =============================================================================
 * game/backdrop.h: what moves behind the menus and the field
 *
 * The engine's menu screens call both functions; what they draw is the
 * game's choice. Everything drawn is a pure function of the clock, so it
 * needs no state and the rules never see it. Both are in world_draw.c.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "render/art.h"
#include "render/renderer.h"

/* Draws the lights for menu tick 'tick' (60 per second), 'alpha' (0..1) of
 * the way to the next, at 'strength' (0..1: play has a dimmer backdrop than
 * the menus). 'art' may be NULL. 'lights' is three colours for the motes,
 * or NULL for the backdrop's own. */
void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights);

/* The title screens' own picture under the lights (none here). */
void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha);
