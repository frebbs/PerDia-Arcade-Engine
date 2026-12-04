/* =============================================================================
 * game/shapes.c: the meshes and palettes (see shapes.h)
 *
 * The tables were laid out by a small script that winds every face of a
 * closed shape outwards and outlines only the real edges (not the diagonal
 * that splits a four-sided face into two triangles). They are data: a shape
 * is changed by changing its numbers, and the orbit_parts test checks that
 * the closed ones still face outwards.
 *
 * 'static const' tables live in the program's read-only data; each Mesh3
 * only points at them (it BORROWS them: nothing is copied or freed).
 * SDL_arraysize(a) is sizeof a / sizeof a[0]: how many elements the array
 * has, worked out by the compiler (it only works on a real array, not on a
 * pointer to one).
 * ============================================================================= */

#include "game/shapes.h"

#include <SDL3/SDL.h>

static const Vec3 LANCER_POINTS[] = {
    { 0.0f, 0.0f, 3.0f },
    { 0.0f, 0.42f, 0.4f },
    { -0.6f, 0.0f, -0.2f },
    { 0.6f, 0.0f, -0.2f },
    { -2.4f, -0.1f, -1.5f },
    { 2.4f, -0.1f, -1.5f },
    { -0.48f, 0.0f, -1.8f },
    { 0.48f, 0.0f, -1.8f },
    { 0.0f, 1.0f, -1.9f },
    { 0.0f, -0.3f, -1.6f },
};
static const Mesh3Line LANCER_LINES[] = {
    { 0, 1, 2 },
};
static const Mesh3Face LANCER_FACES[] = {
    { 0, 1, 2, 0, 1, MESH3_EDGES_ALL },
    { 0, 3, 1, 0, 1, MESH3_EDGES_ALL },
    { 1, 8, 6, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 6, 2, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 1, 3, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 7, 8, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 6, 4, 2, 3, 2, MESH3_EDGES_ALL },
    { 5, 7, 3, 3, 2, MESH3_EDGES_ALL },
    { 4, 6, 2, 0, 2, MESH3_EDGES_ALL },
    { 7, 5, 3, 0, 2, MESH3_EDGES_ALL },
    { 0, 2, 9, 0, 1, MESH3_EDGES_ALL },
    { 0, 9, 3, 0, 1, MESH3_EDGES_ALL },
    { 2, 6, 9, 0, 1, MESH3_EDGES_ALL },
    { 3, 9, 7, 0, 1, MESH3_EDGES_ALL },
    { 6, 8, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 6, 7, 9, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
};
const Mesh3 LANCER_MESH = { LANCER_POINTS, (int)SDL_arraysize(LANCER_POINTS), LANCER_LINES, (int)SDL_arraysize(LANCER_LINES), LANCER_FACES, (int)SDL_arraysize(LANCER_FACES) };

static const Vec3 WASP_POINTS[] = {
    { 0.0f, 0.0f, 3.4f },
    { 0.0f, 0.315f, 0.4f },
    { -0.45f, 0.0f, -0.2f },
    { 0.45f, 0.0f, -0.2f },
    { -1.8f, -0.1f, -0.6f },
    { 1.8f, -0.1f, -0.6f },
    { -0.36f, 0.0f, -1.8f },
    { 0.36f, 0.0f, -1.8f },
    { 0.0f, 0.8f, -1.9f },
    { 0.0f, -0.225f, -1.6f },
};
static const Mesh3Line WASP_LINES[] = {
    { 0, 1, 2 },
};
static const Mesh3Face WASP_FACES[] = {
    { 0, 1, 2, 0, 1, MESH3_EDGES_ALL },
    { 0, 3, 1, 0, 1, MESH3_EDGES_ALL },
    { 1, 8, 6, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 6, 2, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 1, 3, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 7, 8, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 6, 4, 2, 3, 2, MESH3_EDGES_ALL },
    { 5, 7, 3, 3, 2, MESH3_EDGES_ALL },
    { 4, 6, 2, 0, 2, MESH3_EDGES_ALL },
    { 7, 5, 3, 0, 2, MESH3_EDGES_ALL },
    { 0, 2, 9, 0, 1, MESH3_EDGES_ALL },
    { 0, 9, 3, 0, 1, MESH3_EDGES_ALL },
    { 2, 6, 9, 0, 1, MESH3_EDGES_ALL },
    { 3, 9, 7, 0, 1, MESH3_EDGES_ALL },
    { 6, 8, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 6, 7, 9, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
};
const Mesh3 WASP_MESH = { WASP_POINTS, (int)SDL_arraysize(WASP_POINTS), WASP_LINES, (int)SDL_arraysize(WASP_LINES), WASP_FACES, (int)SDL_arraysize(WASP_FACES) };

static const Vec3 BASTION_POINTS[] = {
    { 0.0f, 0.0f, 2.4f },
    { 0.0f, 0.595f, 0.4f },
    { -0.85f, 0.0f, -0.2f },
    { 0.85f, 0.0f, -0.2f },
    { -2.9f, -0.1f, -1.9f },
    { 2.9f, -0.1f, -1.9f },
    { -0.68f, 0.0f, -1.8f },
    { 0.68f, 0.0f, -1.8f },
    { 0.0f, 1.2f, -1.9f },
    { 0.0f, -0.425f, -1.6f },
};
static const Mesh3Line BASTION_LINES[] = {
    { 0, 1, 2 },
};
static const Mesh3Face BASTION_FACES[] = {
    { 0, 1, 2, 0, 1, MESH3_EDGES_ALL },
    { 0, 3, 1, 0, 1, MESH3_EDGES_ALL },
    { 1, 8, 6, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 6, 2, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 1, 3, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 7, 8, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 6, 4, 2, 3, 2, MESH3_EDGES_ALL },
    { 5, 7, 3, 3, 2, MESH3_EDGES_ALL },
    { 4, 6, 2, 0, 2, MESH3_EDGES_ALL },
    { 7, 5, 3, 0, 2, MESH3_EDGES_ALL },
    { 0, 2, 9, 0, 1, MESH3_EDGES_ALL },
    { 0, 9, 3, 0, 1, MESH3_EDGES_ALL },
    { 2, 6, 9, 0, 1, MESH3_EDGES_ALL },
    { 3, 9, 7, 0, 1, MESH3_EDGES_ALL },
    { 6, 8, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 6, 7, 9, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
};
const Mesh3 BASTION_MESH = { BASTION_POINTS, (int)SDL_arraysize(BASTION_POINTS), BASTION_LINES, (int)SDL_arraysize(BASTION_LINES), BASTION_FACES, (int)SDL_arraysize(BASTION_FACES) };

static const Vec3 RAIDER_POINTS[] = {
    { 0.0f, 0.0f, 2.6f },
    { -1.3f, 0.0f, -0.6f },
    { 0.0f, 0.6f, -0.6f },
    { 1.3f, 0.0f, -0.6f },
    { 0.0f, -0.6f, -0.6f },
    { 0.0f, 0.0f, -1.5f },
    { -1.9f, 0.3f, 1.4f },
    { 1.9f, 0.3f, 1.4f },
};
static const Mesh3Line RAIDER_LINES[] = {
    { 1, 6, 2 },
    { 3, 7, 2 },
};
static const Mesh3Face RAIDER_FACES[] = {
    { 2, 1, 0, 0, 1, MESH3_EDGES_ALL },
    { 3, 2, 0, 0, 1, MESH3_EDGES_ALL },
    { 4, 3, 0, 0, 1, MESH3_EDGES_ALL },
    { 1, 4, 0, 0, 1, MESH3_EDGES_ALL },
    { 1, 2, 5, 3, 1, MESH3_EDGES_ALL },
    { 2, 3, 5, 3, 1, MESH3_EDGES_ALL },
    { 3, 4, 5, 3, 1, MESH3_EDGES_ALL },
    { 4, 1, 5, 3, 1, MESH3_EDGES_ALL },
};
const Mesh3 RAIDER_MESH = { RAIDER_POINTS, (int)SDL_arraysize(RAIDER_POINTS), RAIDER_LINES, (int)SDL_arraysize(RAIDER_LINES), RAIDER_FACES, (int)SDL_arraysize(RAIDER_FACES) };

static const Vec3 BOMBER_POINTS[] = {
    { 1.1f, 0.0f, 2.4f },
    { 0.55f, 0.953f, 2.4f },
    { -0.55f, 0.953f, 2.4f },
    { -1.1f, 0.0f, 2.4f },
    { -0.55f, -0.953f, 2.4f },
    { 0.55f, -0.953f, 2.4f },
    { 1.5f, 0.0f, -2.6f },
    { 0.75f, 1.299f, -2.6f },
    { -0.75f, 1.299f, -2.6f },
    { -1.5f, 0.0f, -2.6f },
    { -0.75f, -1.299f, -2.6f },
    { 0.75f, -1.299f, -2.6f },
    { 0.0f, 0.0f, 3.6f },
};
static const Mesh3Face BOMBER_FACES[] = {
    { 12, 0, 1, 3, 2, MESH3_EDGES_ALL },
    { 0, 6, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 0, 7, 1, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 12, 1, 2, 3, 2, MESH3_EDGES_ALL },
    { 1, 7, 8, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 8, 2, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 12, 2, 3, 3, 2, MESH3_EDGES_ALL },
    { 2, 8, 9, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 2, 9, 3, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 12, 3, 4, 3, 2, MESH3_EDGES_ALL },
    { 3, 9, 10, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 3, 10, 4, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 12, 4, 5, 3, 2, MESH3_EDGES_ALL },
    { 4, 10, 11, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 4, 11, 5, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 12, 5, 0, 3, 2, MESH3_EDGES_ALL },
    { 5, 11, 6, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 5, 6, 0, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 11, 10, 9, 0, 2, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 11, 9, 8, 0, 2, MESH3_EDGE_BC },
    { 11, 8, 7, 0, 2, MESH3_EDGE_BC },
    { 11, 7, 6, 0, 2, MESH3_EDGE_BC | MESH3_EDGE_CA },
};
const Mesh3 BOMBER_MESH = { BOMBER_POINTS, (int)SDL_arraysize(BOMBER_POINTS), NULL, 0, BOMBER_FACES, (int)SDL_arraysize(BOMBER_FACES) };

static const Vec3 MINE_POINTS[] = {
    { 1.0f, 0.0f, 0.0f },
    { -1.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f },
    { 0.0f, -1.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, -1.0f },
    { 1.9f, 0.0f, 0.0f },
    { -1.9f, 0.0f, 0.0f },
    { 0.0f, 1.9f, 0.0f },
    { 0.0f, -1.9f, 0.0f },
    { 0.0f, 0.0f, 1.9f },
    { 0.0f, 0.0f, -1.9f },
};
static const Mesh3Line MINE_LINES[] = {
    { 0, 6, 2 },
    { 1, 7, 2 },
    { 2, 8, 2 },
    { 3, 9, 2 },
    { 4, 10, 2 },
    { 5, 11, 2 },
};
static const Mesh3Face MINE_FACES[] = {
    { 0, 2, 4, 3, 1, MESH3_EDGES_ALL },
    { 5, 2, 0, 0, 1, MESH3_EDGES_ALL },
    { 4, 3, 0, 0, 1, MESH3_EDGES_ALL },
    { 0, 3, 5, 3, 1, MESH3_EDGES_ALL },
    { 4, 2, 1, 0, 1, MESH3_EDGES_ALL },
    { 1, 2, 5, 3, 1, MESH3_EDGES_ALL },
    { 1, 3, 4, 3, 1, MESH3_EDGES_ALL },
    { 5, 3, 1, 0, 1, MESH3_EDGES_ALL },
};
const Mesh3 MINE_MESH = { MINE_POINTS, (int)SDL_arraysize(MINE_POINTS), MINE_LINES, (int)SDL_arraysize(MINE_LINES), MINE_FACES, (int)SDL_arraysize(MINE_FACES) };

static const Vec3 ROCK_A_POINTS[] = {
    { -0.525f, 0.85f, 0.0f },
    { 0.478f, 0.774f, 0.0f },
    { -0.517f, -0.836f, 0.0f },
    { 0.587f, -0.949f, 0.0f },
    { 0.0f, -0.537f, 0.869f },
    { 0.0f, 0.515f, 0.833f },
    { 0.0f, -0.568f, -0.92f },
    { 0.0f, 0.575f, -0.931f },
    { 0.717f, 0.0f, -0.443f },
    { 0.952f, 0.0f, 0.588f },
    { -0.751f, 0.0f, -0.464f },
    { -0.747f, 0.0f, 0.462f },
};
static const Mesh3Face ROCK_A_FACES[] = {
    { 0, 11, 5, 3, 1, MESH3_EDGES_ALL },
    { 0, 5, 1, 0, 1, MESH3_EDGES_ALL },
    { 0, 1, 7, 0, 1, MESH3_EDGES_ALL },
    { 0, 7, 10, 3, 1, MESH3_EDGES_ALL },
    { 0, 10, 11, 0, 1, MESH3_EDGES_ALL },
    { 1, 5, 9, 0, 1, MESH3_EDGES_ALL },
    { 5, 11, 4, 3, 1, MESH3_EDGES_ALL },
    { 11, 10, 2, 0, 1, MESH3_EDGES_ALL },
    { 10, 7, 6, 0, 1, MESH3_EDGES_ALL },
    { 7, 1, 8, 3, 1, MESH3_EDGES_ALL },
    { 3, 9, 4, 0, 1, MESH3_EDGES_ALL },
    { 3, 4, 2, 0, 1, MESH3_EDGES_ALL },
    { 3, 2, 6, 3, 1, MESH3_EDGES_ALL },
    { 3, 6, 8, 0, 1, MESH3_EDGES_ALL },
    { 3, 8, 9, 0, 1, MESH3_EDGES_ALL },
    { 4, 9, 5, 3, 1, MESH3_EDGES_ALL },
    { 2, 4, 11, 0, 1, MESH3_EDGES_ALL },
    { 6, 2, 10, 0, 1, MESH3_EDGES_ALL },
    { 8, 6, 7, 3, 1, MESH3_EDGES_ALL },
    { 9, 8, 1, 0, 1, MESH3_EDGES_ALL },
};
const Mesh3 ROCK_A_MESH = { ROCK_A_POINTS, (int)SDL_arraysize(ROCK_A_POINTS), NULL, 0, ROCK_A_FACES, (int)SDL_arraysize(ROCK_A_FACES) };

static const Vec3 ROCK_B_POINTS[] = {
    { -0.551f, 0.892f, 0.0f },
    { 0.436f, 0.705f, 0.0f },
    { -0.558f, -0.903f, 0.0f },
    { 0.565f, -0.914f, 0.0f },
    { 0.0f, -0.518f, 0.838f },
    { 0.0f, 0.493f, 0.798f },
    { 0.0f, -0.504f, -0.816f },
    { 0.0f, 0.516f, -0.835f },
    { 0.848f, 0.0f, -0.524f },
    { 0.728f, 0.0f, 0.45f },
    { -0.732f, 0.0f, -0.453f },
    { -0.836f, 0.0f, 0.516f },
};
static const Mesh3Face ROCK_B_FACES[] = {
    { 0, 11, 5, 3, 1, MESH3_EDGES_ALL },
    { 0, 5, 1, 0, 1, MESH3_EDGES_ALL },
    { 0, 1, 7, 0, 1, MESH3_EDGES_ALL },
    { 0, 7, 10, 3, 1, MESH3_EDGES_ALL },
    { 0, 10, 11, 0, 1, MESH3_EDGES_ALL },
    { 1, 5, 9, 0, 1, MESH3_EDGES_ALL },
    { 5, 11, 4, 3, 1, MESH3_EDGES_ALL },
    { 11, 10, 2, 0, 1, MESH3_EDGES_ALL },
    { 10, 7, 6, 0, 1, MESH3_EDGES_ALL },
    { 7, 1, 8, 3, 1, MESH3_EDGES_ALL },
    { 3, 9, 4, 0, 1, MESH3_EDGES_ALL },
    { 3, 4, 2, 0, 1, MESH3_EDGES_ALL },
    { 3, 2, 6, 3, 1, MESH3_EDGES_ALL },
    { 3, 6, 8, 0, 1, MESH3_EDGES_ALL },
    { 3, 8, 9, 0, 1, MESH3_EDGES_ALL },
    { 4, 9, 5, 3, 1, MESH3_EDGES_ALL },
    { 2, 4, 11, 0, 1, MESH3_EDGES_ALL },
    { 6, 2, 10, 0, 1, MESH3_EDGES_ALL },
    { 8, 6, 7, 3, 1, MESH3_EDGES_ALL },
    { 9, 8, 1, 0, 1, MESH3_EDGES_ALL },
};
const Mesh3 ROCK_B_MESH = { ROCK_B_POINTS, (int)SDL_arraysize(ROCK_B_POINTS), NULL, 0, ROCK_B_FACES, (int)SDL_arraysize(ROCK_B_FACES) };

static const Vec3 CRATE_POINTS[] = {
    { -1.0f, -1.0f, -1.0f },
    { -1.0f, -1.0f, 1.0f },
    { -1.0f, 1.0f, -1.0f },
    { -1.0f, 1.0f, 1.0f },
    { 1.0f, -1.0f, -1.0f },
    { 1.0f, -1.0f, 1.0f },
    { 1.0f, 1.0f, -1.0f },
    { 1.0f, 1.0f, 1.0f },
};
static const Mesh3Line CRATE_LINES[] = {
    { 3, 5, 2 },
    { 1, 7, 2 },
};
static const Mesh3Face CRATE_FACES[] = {
    { 4, 6, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 4, 7, 5, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 0, 1, 3, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 0, 3, 2, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 2, 3, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 2, 7, 6, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 0, 4, 5, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 0, 5, 1, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 1, 5, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 7, 3, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 0, 2, 6, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 0, 6, 4, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
};
const Mesh3 CRATE_MESH = { CRATE_POINTS, (int)SDL_arraysize(CRATE_POINTS), CRATE_LINES, (int)SDL_arraysize(CRATE_LINES), CRATE_FACES, (int)SDL_arraysize(CRATE_FACES) };

static const Vec3 CELL_POINTS[] = {
    { 0.7f, 0.0f, 0.0f },
    { -0.7f, 0.0f, 0.0f },
    { 0.0f, 1.4f, 0.0f },
    { 0.0f, -1.4f, 0.0f },
    { 0.0f, 0.0f, 0.7f },
    { 0.0f, 0.0f, -0.7f },
};
static const Mesh3Face CELL_FACES[] = {
    { 0, 2, 4, 3, 2, MESH3_EDGES_ALL },
    { 5, 2, 0, 3, 2, MESH3_EDGES_ALL },
    { 4, 3, 0, 3, 2, MESH3_EDGES_ALL },
    { 0, 3, 5, 3, 2, MESH3_EDGES_ALL },
    { 4, 2, 1, 3, 2, MESH3_EDGES_ALL },
    { 1, 2, 5, 3, 2, MESH3_EDGES_ALL },
    { 1, 3, 4, 3, 2, MESH3_EDGES_ALL },
    { 5, 3, 1, 3, 2, MESH3_EDGES_ALL },
};
const Mesh3 CELL_MESH = { CELL_POINTS, (int)SDL_arraysize(CELL_POINTS), NULL, 0, CELL_FACES, (int)SDL_arraysize(CELL_FACES) };

/* ---- palettes (art direction: colours stay in code) ----------------------- */

static const Color FIGHTER_PALETTES[SHIP_COUNT][SHAPE_PALETTE] = {
    { { 0.02f, 0.06f, 0.10f, 1.0f }, { 0.3f, 0.95f, 1.0f, 1.0f }, { 1.0f, 0.4f, 0.85f, 1.0f }, { 0.05f, 0.25f, 0.35f, 1.0f } },
    { { 0.03f, 0.08f, 0.03f, 1.0f }, { 0.55f, 1.0f, 0.45f, 1.0f }, { 1.0f, 0.9f, 0.3f, 1.0f }, { 0.15f, 0.3f, 0.08f, 1.0f } },
    { { 0.09f, 0.05f, 0.02f, 1.0f }, { 1.0f, 0.65f, 0.25f, 1.0f }, { 0.4f, 0.8f, 1.0f, 1.0f }, { 0.3f, 0.15f, 0.05f, 1.0f } },
};

static const Color FOE_PALETTES[FOE_KIND_COUNT][SHAPE_PALETTE] = {
    { { 0.08f, 0.01f, 0.03f, 1.0f }, { 1.0f, 0.25f, 0.35f, 1.0f }, { 1.0f, 0.7f, 0.3f, 1.0f }, { 0.3f, 0.03f, 0.08f, 1.0f } },   /* raider: red */
    { { 0.06f, 0.02f, 0.08f, 1.0f }, { 0.85f, 0.35f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.6f, 1.0f }, { 0.25f, 0.06f, 0.3f, 1.0f } },   /* bomber: violet */
    { { 0.07f, 0.06f, 0.01f, 1.0f }, { 1.0f, 0.85f, 0.2f, 1.0f }, { 1.0f, 0.4f, 0.1f, 1.0f }, { 0.3f, 0.2f, 0.02f, 1.0f } },     /* mine: amber */
};

static const Color ROCK_PALETTE[SHAPE_PALETTE] = {
    { 0.05f, 0.045f, 0.06f, 1.0f }, { 0.55f, 0.5f, 0.7f, 1.0f }, { 0.4f, 0.4f, 0.55f, 1.0f }, { 0.09f, 0.08f, 0.11f, 1.0f },
};

static const Color CRATE_PALETTES[WEAPON_COUNT][SHAPE_PALETTE] = {
    { { 0.02f, 0.06f, 0.1f, 1.0f }, { 0.3f, 0.95f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.05f, 0.2f, 0.3f, 1.0f } },
    { { 0.03f, 0.08f, 0.03f, 1.0f }, { 0.5f, 1.0f, 0.4f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.1f, 0.3f, 0.1f, 1.0f } },
    { { 0.08f, 0.03f, 0.06f, 1.0f }, { 1.0f, 0.4f, 0.8f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.1f, 0.2f, 1.0f } },
    { { 0.09f, 0.06f, 0.02f, 1.0f }, { 1.0f, 0.7f, 0.25f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.2f, 0.05f, 1.0f } },
};

static const Color CELL_PALETTE[SHAPE_PALETTE] = {
    { 0.02f, 0.08f, 0.06f, 1.0f }, { 0.4f, 1.0f, 0.8f, 1.0f }, { 0.75f, 1.0f, 0.9f, 1.0f }, { 0.15f, 0.6f, 0.45f, 1.0f },
};

const Mesh3 *shapes_fighter(ShipType type)
{
    switch (type) {
    case SHIP_FAST:  return &WASP_MESH;
    case SHIP_HEAVY: return &BASTION_MESH;
    case SHIP_BALANCED:
    case SHIP_COUNT:
    default:         return &LANCER_MESH;
    }
}

const Mesh3 *shapes_rock(int shape)
{
    return shape == 1 ? &ROCK_B_MESH : &ROCK_A_MESH;
}

bool shapes_closed(const Mesh3 *mesh)
{
    /* The fighters have wings: thin, open shapes, drawn without culling. */
    return mesh != &LANCER_MESH && mesh != &WASP_MESH && mesh != &BASTION_MESH;
}

const Color *shapes_fighter_palette(ShipType type)
{
    return FIGHTER_PALETTES[(type >= 0 && type < SHIP_COUNT) ? (int)type : 0];
}

const Color *shapes_foe_palette(FoeKind kind)
{
    return FOE_PALETTES[(kind >= 0 && kind < FOE_KIND_COUNT) ? (int)kind : 0];
}

const Color *shapes_rock_palette(void)
{
    return ROCK_PALETTE;
}

const Color *shapes_crate_palette(WeaponId weapon)
{
    return CRATE_PALETTES[(weapon >= 0 && weapon < WEAPON_COUNT) ? (int)weapon : 0];
}

const Color *shapes_cell_palette(void)
{
    return CELL_PALETTE;
}

Color shapes_foe_color(FoeKind kind)
{
    return shapes_foe_palette(kind)[1];
}

Color shapes_weapon_color(WeaponId weapon)
{
    return shapes_crate_palette(weapon)[1];
}
