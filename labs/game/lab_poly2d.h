/* =============================================================================
 * game/lab_poly2d.h: the POLY2D lab: turned shapes that collide by their shape
 *
 * What it shows: physics/poly2d.h. Four shapes turn in place (a triangle, a
 * long rectangle, a pentagon, an octagon) round a round post. The player's
 * shape (a square, a triangle or a hexagon: FIRE changes it) moves with the
 * MOVE keys (WASD) and turns with LOOK left / right (the arrows). Running
 * into a shape, it is pushed out by the separating axis test's least
 * push-out (poly2_overlap; poly2_circle for the post), drawn as an arrow
 * fourteen times its length; the corners that poked in are ringed
 * (poly2_points_inside). A ray from the player's nose stops at the first
 * shape it enters, with that edge's normal (poly2_ray). The pointer lights
 * the shape it is inside (poly2_contains).
 *
 * The state is fixed size with no pointers; game/lab.c zeroes it before
 * start. Every field is 4 bytes wide, so the struct has no padding and the
 * labs test can compare two runs byte for byte.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/math.h"
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

/* The turning shapes, and the round post after them (its index is
 * LAB_POLY2D_SHAPES in the per-obstacle arrays below). */
#define LAB_POLY2D_SHAPES 4
#define LAB_POLY2D_OBSTACLES (LAB_POLY2D_SHAPES + 1)
/* The most contact points kept from one tick. */
#define LAB_POLY2D_CONTACTS 16

typedef struct LabPoly2d {
    Vec2  pos, prev_pos;                       /* the player's shape's middle (prev_: last tick's, for smooth drawing) */
    float angle, prev_angle;                   /* its turn, radians */
    int   kind;                                /* its shape: 0 a square, 1 a triangle, 2 a hexagon */
    float spin[LAB_POLY2D_SHAPES];             /* each turning shape's turn, radians */
    float prev_spin[LAB_POLY2D_SHAPES];
    Vec2  push[LAB_POLY2D_OBSTACLES];          /* the last push-out each obstacle gave the player */
    float push_glow[LAB_POLY2D_OBSTACLES];     /* 1 when it pushed this tick, fading to 0 */
    Uint32 touching;                           /* bit i: obstacle i pushed the player this tick */
    Vec2  contacts[LAB_POLY2D_CONTACTS];       /* corners inside another shape, before the push */
    int   contact_count;
    Vec2  mouse;                               /* the pointer, screen units */
    int   hover;                               /* the obstacle under the pointer, LAB_POLY2D_OBSTACLES for the player's, -1 none */
    int   ray_hit;                             /* the obstacle the nose ray stops at, or -1 */
    float ray_t;                               /* how far along the ray, 0..1 */
    Vec2  ray_normal;                          /* the normal of the edge it entered */
    int   bumps;                               /* contacts begun (a touch after none), for the tests */
} LabPoly2d;

/* Starts the lab: the player's square in the middle, the shapes turned a little. */
void lab_poly2d_start(LabPoly2d *s, Uint64 seed);

/* One tick: the shapes turn, the player moves and turns, and is pushed out
 * of whatever it overlaps; the contacts, the ray and the pointer's shape. */
void lab_poly2d_update(LabPoly2d *s, const LabTick *t);

/* The shapes, the pushes as arrows, the contacts, the ray and a line of help. */
void lab_poly2d_draw(const LabPoly2d *s, Renderer *r, float alpha, float time);

/* Drives into one shape after another, turning as it goes, the pointer
 * sweeping across the shapes, and changes its shape now and then. */
void lab_poly2d_bot(const LabPoly2d *s, Input *in, Uint64 tick);
