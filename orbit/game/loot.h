/* =============================================================================
 * game/loot.h: power cells, weapon crates and the dock
 *
 * A POWER CELL comes from the smallest rocks. Flown into, it is carried in
 * the cargo bay (an Inventory, ui/inventory.h, shown as a row of slots).
 * Flying through THE DOCK in the station's hub delivers every cell carried:
 * each one scrubs a patch of the swarm off the hull, points rise with how
 * many came in at once, and the shield is topped up.
 * A WEAPON CRATE comes from a downed raider or bomber: rounds for one
 * weapon, or a level up when it is already full.
 * ============================================================================= */
#pragma once

#include "game/world.h"

void loot_drop_cell(World *w, Vec3 at, Vec3 vel);
void loot_drop_crate(World *w, Vec3 at, Vec3 vel);

/* One tick: drifting, fading, being picked up, and the dock. */
void loot_update(World *w, float dt);

/* How many pickups of 'kind' are out there. */
int loot_count(const World *w, PickupKind kind);
