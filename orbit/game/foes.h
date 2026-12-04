/* =============================================================================
 * game/foes.h: the foes of PerDia Orbit
 *
 *   RAIDER  hunts the fighter: chases a point ahead of it, breaks away when
 *           too close, and fires bolts LED to where the fighter will be
 *           (physics/aim3d.h's aim3_solution, with no gravity in space).
 *   BOMBER  makes for a cell of the ring's hull; one that gets there seeds
 *           the swarm (physics/spread.h) and is gone. The ones to stop.
 *   MINE    drifts in a cluster near the ring. When the fighter comes near
 *           it arms, and a moment later blows: fly on, or shoot it first.
 * Raiders and bombers steer by turning their heading a share of the way to
 * where they want to go each tick, so they fly in curves; they look away
 * from the station when they would hit it.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* One foe of 'kind' arriving from the edge of the patrol (or, a mine, in a
 * cluster round the ring). False if the pool is full. */
bool foes_spawn(World *w, FoeKind kind);

/* One tick of every foe. */
void foes_update(World *w, float dt);

/* Foe 'i' takes 'damage' at 'at'. Destroyed at 0: points, the combo, an
 * event, sometimes a crate. True if that destroyed it. */
bool foes_hit(World *w, int i, int damage, Vec3 at);

/* Every foe as a target for the lock: one Aim3Candidate per pool slot
 * (inactive ones marked so), filling 'out' (FOE_MAX of them). */
void foes_candidates(const World *w, Aim3Candidate out[FOE_MAX]);

/* How big foe 'kind' is: what touches it, metres. */
float foes_radius(FoeKind kind);
