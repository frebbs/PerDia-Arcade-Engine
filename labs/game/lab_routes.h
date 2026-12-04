/* =============================================================================
 * game/lab_routes.h: the ROUTES lab: traffic on routes, far by time and
 * near steered (systems/route.h)
 *
 * What it shows: a top-down field with four routes (two loops, one with
 * stops at its corners, a one-way zigzag whose movers start again at its
 * end) and forty movers on them. The player is a circle moved with MOVE
 * (WASD, the left stick). Around it a RouteLod picks the movers to FLY:
 * they turn into the hot colour, are steered as bodies (cutting corners,
 * slowing into stops, a line to the waypoint they head for), and at most
 * a budget of them at once; the rest glide exactly along the lines by time.
 * The inner ring is where a mover becomes near, the outer where it goes far
 * again (the band between: hysteresis). FIRE shows or hides the routes.
 * The line at the top counts the near movers, the budget, the movers
 * refused for it, the handovers and the largest snap back onto a route.
 *
 * The state is fixed in size (the routes are copied in, the movers are a
 * pool); no pointer it owns. Its ints in place of bools keep the structs
 * free of padding (tests/test_labs.c compares two runs byte for byte).
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "render3d/math3d.h"
#include "systems/route.h"
#include "game/lab_tick.h"

enum { LAB_ROUTES_ROUTES = 4, LAB_ROUTES_MOVERS = 40 };

/* One mover: its place along its route (follow), and as a body (pos, vel:
 * the far update writes them from the follower, the near update steers
 * them). The world is the screen's ground: x across, z down the screen. */
typedef struct LabRoutesMover {
    RouteFollower follow;
    Vec3  pos, prev_pos;   /* prev_pos: last tick's, for smooth drawing */
    Vec3  vel;
    float speed;           /* its cruise, units a second */
    int   route;           /* which of the lab's routes */
    int   near;            /* 1: flown this tick */
    int   handovers;       /* how often it changed between far and near (and it fills the struct's last 4 bytes) */
} LabRoutesMover;

typedef struct LabRoutes {
    Route          routes[LAB_ROUTES_ROUTES];
    LabRoutesMover movers[LAB_ROUTES_MOVERS];
    RouteLod       lod;
    Vec3           player, prev_player;
    int            show_routes;   /* FIRE toggles it */
    int            to_near;       /* handovers far to near, so far */
    int            to_far;        /* and near to far */
    int            most_near;     /* the most movers near at once */
    int            refused_ticks; /* ticks when the budget turned a mover away */
    int            restarts;      /* one-way movers started again at the beginning */
    float          max_snap;      /* the largest snap onto a route at a near-to-far handover */
} LabRoutes;

/* Starts the lab: the routes, the movers spread along them, the player in the middle. */
void lab_routes_start(LabRoutes *s, Uint64 seed);

/* One tick: the player moves, the RouteLod picks the near movers, each mover is handed over and moved. */
void lab_routes_update(LabRoutes *s, const LabTick *t);

/* The routes, the movers (far cool, near hot), the player's rings and the counts. */
void lab_routes_draw(const LabRoutes *s, Renderer *r, float alpha, float time);

/* Drives the player round a long loop through the traffic, and toggles the routes now and then. */
void lab_routes_bot(const LabRoutes *s, Input *in, Uint64 tick);
