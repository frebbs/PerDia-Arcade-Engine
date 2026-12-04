/* =============================================================================
 * game/world_internal.h: what the arena's world_*.c files share
 *
 * Not part of the game's contract with the engine: only world.c and
 * world_enemies.c include it. A function listed here is defined in one of
 * them and called from the other.
 * ============================================================================= */
#pragma once

#include "game/world.h"

/* ---- world.c --------------------------------------------------------------- */

/* Adds an event to this tick's queue, with the snapshot every event carries. */
void world_emit(World *w, EventType type, int value, float x);
void world_add_score(World *w, int points, float x);    /* times the difficulty's multiplier; may earn a life */
void world_combo_hit(World *w, float x);                /* an enemy was shot: the multiplier rises */
/* A life is lost. 'drowned': he fell in water, which no invulnerability
 * saves him from (he comes back on the land he left). */
void world_kill_player(World *w, bool drowned);

/* The numbers a body moves by on this land, for something whose feet are
 * 'feet' below its middle. Returned BY VALUE: a small struct of floats. */
GroundBodyMove world_body_move(float feet);

/* ---- world_enemies.c ------------------------------------------------------- */

void enemies_start_wave(World *w);                      /* this wave's count and clock */
void enemies_update(World *w, float dt);                /* arrivals, movement, touching the figure */
void enemies_clear(World *w, bool with_effects);        /* every enemy off the field */

/* The index of an enemy the path a-b passes through, or -1. */
int  enemy_on_path(const World *w, Vec2 a, Vec2 b);

/* Enemy 'index' is destroyed. 'by_shot': the player's doing (combo, points,
 * the event, perhaps a pickup); false: it just goes (it touched him, a cheat). */
void enemy_destroy(World *w, int index, bool by_shot);

void pickups_update(World *w, float dt);                /* falling, fading, being taken */

/* ---- world_objects.c ------------------------------------------------------- */

/* Object 'index' was hit by a shot: a crate breaks (and is remembered as
 * broken); a platform just stops the shot. True if it broke. */
bool object_shot(World *w, int index);
