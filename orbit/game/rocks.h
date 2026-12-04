/* =============================================================================
 * game/rocks.h: the rocks tumbling round the station
 *
 * Each rock keeps its orientation as a quaternion and turns by its own
 * small quaternion every tick (render3d/orient3d.h), so it tumbles about
 * an axis of its own. A big rock shot apart leaves two smaller ones flying
 * apart; the smallest may leave a POWER CELL. A rock bounces off the
 * station, and knocks the fighter about (collide3d's push-out for two
 * balls), costing shield by how hard they met. The field is kept topped
 * up from the patrol's edge.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* The field at the start of a game: tune.rock_count rocks. */
void rocks_fill(World *w);

/* One tick: tumbling, drifting, bouncing; and a new rock from the edge
 * when the field is thin. */
void rocks_update(World *w, float dt);

/* Rock 'i' takes 'damage' at 'at'. True if it broke. */
bool rocks_hit(World *w, int i, int damage, Vec3 at);

/* How big a rock of 'size' (1..3) is: the radius of its ball, metres. */
float rocks_radius(int size);

int rocks_alive(const World *w);
