/* =============================================================================
 * game/flight.h: flying the fighter, and the camera that follows it
 *
 * The fighter turns about its OWN axes: the mouse's motion (or the arrows,
 * or the right stick) yaws it about its up and pitches it about its right,
 * the roll keys turn it about its nose. Its orientation is a quaternion
 * (render3d/orient3d.h), multiplied on the right by each small turn, so the
 * turns are always "from where it points now": a loop is a loop whatever
 * way up it is. Thrust pushes along its nose, the slide keys along its
 * wings; space here has a little drag, so it coasts to a stop (an arcade
 * choice). The afterburner (BOOST) adds thrust and top speed while its
 * charge lasts.
 *
 * The camera is moved in the tick too (World.cam, render3d/chase3d.h), so
 * it is part of the deterministic state the tests can check: CHASE eases
 * after the fighter from behind and above, COCKPIT sits in it.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* The fighter at its start, facing the station, invulnerable for 'invuln'
 * seconds; the camera put behind it at once. */
void flight_spawn(World *w, float invuln);

/* One tick of flying from 'in': turns, thrust, the afterburner, moving,
 * the station's walls, the patrol edge and the shield. Does nothing for a
 * fighter that is not alive. */
void flight_update(World *w, const Input *in, float dt);

/* One tick of the camera (after the fighter has moved). */
void flight_camera(World *w, float dt);

/* Where the camera sits in the fighter's frame: behind and above it, or
 * in the cockpit. */
Chase3Offset flight_camera_offset(const World *w);

/* The fighter's right, up and forward now; and between the last two ticks. */
Basis3 flight_basis(const Fighter *f);
Basis3 flight_basis_at(const Fighter *f, float alpha);

/* Where wing gun 'side' (0 left, 1 right) fires from. */
Vec3 flight_muzzle(const World *w, int side);
