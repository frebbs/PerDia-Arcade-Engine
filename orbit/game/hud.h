/* =============================================================================
 * game/hud.h: the HUD over the 3D scene (hud_draw.c)
 *
 * The aim (where the guns point, and the lock's brackets and lead ring),
 * arrows to bombers off the screen, the radar, the top strip, the shield,
 * the afterburner, the weapon rack, the cargo bay, the station's radio and
 * the big words. Where each block sits is a HUD ANCHOR from the tuning file
 * (ui/hud.h): hud_status_anchor = 6 puts the shield in the bottom-left
 * corner, and changing the number moves it without touching the code.
 * ============================================================================= */
#pragma once

#include "render/renderer.h"
#include "render3d/orient3d.h"
#include "game/world.h"

void hud_draw(const World *w, Renderer *r, const View3R *v, float alpha);
