/* =============================================================================
 * game/sky.h: what is far away: the stars, the gas giant and its rings, the
 * sun, and the dust that streams past
 *
 * Everything here is drawn through the camera (a View3R, which may roll)
 * but is so far off that it moves only as the camera TURNS: its places are
 * worked out from the eye each frame (eye + a direction x a great
 * distance). The stars and the dust are the engine's (render3d/sky3d.h:
 * hashed, nothing stored; the dust one mote per box round the eye, so it
 * slides past as the fighter flies and shows how fast it goes); the
 * planet, its rings and the sun are this game's.
 * Shared by the game (scene_draw.c) and the menus (backdrop.c).
 * ============================================================================= */
#pragma once

#include "render/renderer.h"
#include "render3d/orient3d.h"

/* The stars, 'strength' (0..1) bright, twinkling with 'time' (seconds). */
void sky_stars(Renderer *r, const View3R *v, float strength, float time);

/* The sun's glow, the gas giant and its rings. */
void sky_planet(Renderer *r, const View3R *v, float strength);

/* The dust round the eye, streaked along 'vel' (the camera's velocity,
 * metres per second). */
void sky_dust(Renderer *r, const View3R *v, Vec3 vel);
