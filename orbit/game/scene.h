/* =============================================================================
 * game/scene.h: drawing the 3D scene (scene_draw.c)
 *
 * world_draw (world.h) draws the game; these pieces are shared with the
 * menus' backdrop (backdrop.c), which shows the station turning without a
 * World.
 * ============================================================================= */
#pragma once

#include "render/renderer.h"
#include "render3d/orient3d.h"
#include "game/world.h"

/* The camera for the play view: at 'eye', turned as 'basis'. */
void scene_view(View3R *v, Vec3 eye, const Basis3 *basis);

/* Draws the station alone (sorted far to near), its ring turned by 'spin',
 * with 'swarm' on its hull (NULL: a clean hull), at clock 'time'. */
void scene_draw_station(Renderer *r, const View3R *v, float spin, const Spread *swarm, float time);

/* The fog: 1 near, fading to a floor far off (by depth along the view). */
float scene_fog(float depth);
