/* =============================================================================
 * game/scenery.h: what the arena looks like behind and around the action
 *
 * Only looks: nothing here is ever touched, hit or stood on, and nothing is
 * stored. Every hill, tree and blade of grass is worked out from WHERE it
 * is (a slot number along the world, turned into repeatable "random"
 * numbers by parallax_hash01), so it is the same each time the player
 * comes back to it, and the rules (game/world.c) never know it exists.
 *
 * Four steps, in the order world_draw calls them:
 *   1. the sky and the planet               (screen coordinates)
 *   2. three ridges of far hills, parallax  (screen coordinates)
 *   3. trees, behind the land               (world coordinates)
 *   4. grass, bushes and rocks, on the land (world coordinates)
 * ============================================================================= */
#pragma once

#include "game/world.h"
#include "render/renderer.h"

/* The sky's colours and the planet. Before the backdrop's drifting lights. */
void scenery_draw_sky(Renderer *r, float time);

/* The far hills, for a camera at world x 'camera_x'. After the lights
 * (the hills hide the ones low in the sky). */
void scenery_draw_ridges(Renderer *r, float camera_x);

/* The trees standing between world x 'view_min' and 'view_max'. Inside
 * camera_begin, before the land (its fill covers their feet). */
void scenery_draw_trees(const World *w, Renderer *r, float view_min, float view_max);

/* Lines under the surface, grass, bushes and rocks. After the land. */
void scenery_draw_growth(const World *w, Renderer *r, float view_min, float view_max);
