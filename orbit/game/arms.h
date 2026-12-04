/* =============================================================================
 * game/arms.h: the fighter's weapons, its target lock, and the bolts fired
 * at it
 *
 * The weapons are the slots of a RACK (systems/rack.h): PULSE never runs out,
 * FAN, SEEKER and FLAK have rounds, filled and raised a level by crates.
 * The number keys take one in hand, the wheel or NEXT / PREVIOUS step
 * through the ready ones.
 *
 * The LOCK (physics/aim3d.h) picks the foe nearest the nose within a cone
 * and holds it; after tune.lock_time it is LOCKED and solved: aim3_solution
 * says which way to fire so a shot meets it. The pulse leans that way when
 * AIM HELP is on (aim3_fire_direction); a seeker steers for the locked foe;
 * a flak shell is fused to burst at its distance.
 *
 * A shot is tested against everything it could meet on this tick's path by
 * SWEEPING a small ball along it (collide3d's sweep3_sphere_sphere and the
 * station's segment test), so a fast shot never passes through a thin
 * thing between two ticks. A shot that hits the ring where the swarm is
 * clears that cell.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* The rack for the fighter flown: every slot at level 1, the pulse in hand,
 * the fighter's seekers loaded. Clears the lock. */
void arms_init(World *w);

/* One tick of the controls (weapon choice, the lock, the trigger). */
void arms_update(World *w, const Input *in, float dt);

/* One tick of every shot and bolt in flight. */
void arms_shots_update(World *w, float dt);

/* A foe's bolt from 'from' at velocity 'vel'. False if the pool is full. */
bool arms_fire_bolt(World *w, Vec3 from, Vec3 vel);

/* The weapon's name on the HUD ("PULSE"), and the speed of its shots. */
const char *arms_name(WeaponId weapon);
float arms_shot_speed(WeaponId weapon);
