/* =============================================================================
 * game/shapes.h: the 3D vector shapes of PerDia Orbit, and their colours
 *
 * Each shape is a Mesh3 (render3d/mesh3d.h): points, lines and faces as
 * 'static const' tables in shapes.c, with +z its nose, +y its top and +x its
 * right, about one unit across (the code scales them). The closed, convex
 * ones (rocks, mines, crates, cells, the raider and the bomber) list every
 * face so that cross(b - a, c - a) points out of the shape, and are drawn
 * with back-face culling; the test orbit_parts checks the winding.
 *
 * Palettes: slot 0 the dark fill, 1 the main outline, 2 the accent lines,
 * 3 the accent fill.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include "render3d/mesh3d.h"
#include "game/ship.h"
#include "game/world.h"

extern const Mesh3 LANCER_MESH, WASP_MESH, BASTION_MESH;
extern const Mesh3 RAIDER_MESH, BOMBER_MESH, MINE_MESH;
extern const Mesh3 ROCK_A_MESH, ROCK_B_MESH, CRATE_MESH, CELL_MESH;

enum { SHAPE_PALETTE = 4, ROCK_SHAPES = 2 };

/* The mesh of fighter 'type', and of rock shape 'shape' (0 or 1). */
const Mesh3 *shapes_fighter(ShipType type);
const Mesh3 *shapes_rock(int shape);

/* Whether a mesh is closed and convex: drawn with back-face culling. */
bool shapes_closed(const Mesh3 *mesh);

/* The four colours of each thing (pointers into static tables: read only). */
const Color *shapes_fighter_palette(ShipType type);
const Color *shapes_foe_palette(FoeKind kind);
const Color *shapes_rock_palette(void);
const Color *shapes_crate_palette(WeaponId weapon);
const Color *shapes_cell_palette(void);

/* The neon colour a foe and a weapon are known by (radar, HUD, effects). */
Color shapes_foe_color(FoeKind kind);
Color shapes_weapon_color(WeaponId weapon);
