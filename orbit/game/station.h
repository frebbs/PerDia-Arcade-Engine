/* =============================================================================
 * game/station.h: THE SPINDLE, the station the game is about
 *
 * Three parts, all about the origin:
 *   THE RING   a tube of radius tune.station_tube round a circle of radius
 *              tune.station_ring, lying flat (in the x-z plane). It turns
 *              slowly about the up axis (Station.spin). Its surface is a
 *              torus, so a grid of cells on it wraps both ways: that grid is
 *              the SWARM's (physics/spread.h), HULL_U cells round the ring
 *              by HULL_V round the tube.
 *   THE HUB    a block in the middle, tune.hub_half each side of the up axis
 *              and tune.hub_height above and below, with THE DOCK through it
 *              along the up axis: a square tunnel tune.dock_half each side,
 *              open at both ends. A fighter that flies through it with power
 *              cells delivers them.
 *   4 SPOKES   from the hub to the ring, turning with the ring.
 * The hub's walls are four boxes round the dock (collide3d's Aabb3), the
 * spokes are capsules, the ring is worked out here (the distance from a
 * point to a circle). Everything is a pure function of the Station and its
 * arguments, so the tests can ask about any point.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "physics/collide3d.h"
#include "game/world.h"

enum { STATION_WALLS = 4, STATION_SPOKES = 4 };

/* An empty hull and a still ring. */
void station_init(Station *s);

/* One tick: the ring turns, the swarm spreads every tune.swarm_step seconds
 * by 'chance'. True if the swarm grew this tick. */
bool station_update(World *w, float dt, float chance);

/* The share of the hull the swarm holds, 0..1. */
float station_swarm_share(const Station *s);

/* How far 'p' is from the surface of the ring's tube (negative: inside it). */
float station_ring_distance(Vec3 p);

/* The hub's four walls, and spoke 'k' (0..3) at ring angle 'spin'. */
Aabb3 station_wall(int k);
Capsule3 station_spoke(float spin, int k);

/* True if 'p' is inside the dock. */
bool station_in_dock(Vec3 p);

/* Pushes a ball at '*pos' of 'radius' out of every part of the station it
 * is sunk into, and takes the part of '*vel' going into the surface away
 * (it slides along). Returns how fast it was going INTO the surface (0: no
 * touch): the game turns that into damage. */
float station_push(const Station *s, Vec3 *pos, Vec3 *vel, float radius);

/* The first place the segment a-b meets the station, or false. '*on_ring'
 * says whether that was the ring's hull (where the swarm lives). */
bool station_segment_hit(const Station *s, Vec3 a, Vec3 b, Vec3 *at, bool *on_ring);

/* The hull cell (u, v) under a point near the ring, for a ring turned by
 * 'spin'. */
void station_hull_cell(float spin, Vec3 p, int *u, int *v);

/* The world place of the middle of hull cell (u, v) (fractions allowed),
 * 'lift' metres off the surface, for a ring turned by 'spin'; and the way
 * out of the surface there (length 1). */
Vec3 station_hull_point(float spin, float u, float v, float lift);
Vec3 station_hull_normal(float spin, float u, float v);
