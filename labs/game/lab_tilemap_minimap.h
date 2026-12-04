/* =============================================================================
 * game/lab_tilemap_minimap.h: the TILE MAP MINIMAP lab (ui/tilemap_minimap.h)
 *
 * What it shows: a Tilemap's minimap in the top right corner of the HUD. A
 * map of rooms and corridors is made from the seed (physics/mapgen.h) and
 * walked top-down with the MOVE keys (WASD) under a camera that follows
 * (render/camera.h). The minimap shows the walls the walker has seen
 * bright and the rest dim, the explored floor, the room he is in lit, the
 * camera's view as a rectangle, a few wanderers as squares, the far room
 * as a gold marker (held at the rim as an arrow when it is off the map),
 * and the walker as an arrow along his heading. FIRE switches between the
 * map CENTRED on him and the WHOLE map; the wheel (two fingers on a
 * trackpad) or the up and down arrows zoom the centred one. The bot walks
 * to each room in turn, round the walls (physics/flow.h).
 *
 * The state: the map and its rooms, the walker, the camera, the wanderers
 * and the KNOWN mask (one byte a cell: seen or not), all fixed size; no
 * pointer is kept.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "physics/mapgen.h"
#include "physics/tilemap.h"
#include "render/camera.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

/* The lab's map size in cells, and how many wanderers walk it. */
enum { LAB_TMM_COLS = 64, LAB_TMM_ROWS = 36, LAB_TMM_WANDERERS = 5 };

/* A wanderer: a blip that walks a straight line and turns when it meets a wall. */
typedef struct LabTmmWanderer {
    Vec2 pos, prev_pos;   /* world units, now and one tick ago */
    Vec2 dir;             /* the way it walks: one of the four axes, length 1 */
} LabTmmWanderer;

typedef struct LabTilemapMinimap {
    Tilemap        map;                          /* the rooms and corridors, cell (0, 0) at world (0, 0) */
    MapRoom        rooms[MAP_ROOMS_MAX];         /* mapgen's rooms, in the order they were joined */
    int            room_count;
    Camera         camera;                       /* follows the walker */
    Vec2           pos, prev_pos;                /* the walker, world units */
    float          heading;                      /* the way he last walked, radians (+y down) */
    float          zoom;                         /* the centred map's scale: screen units per world unit */
    LabTmmWanderer wanderers[LAB_TMM_WANDERERS];
    int            floor_count;                  /* open cells on the map */
    int            known_floor;                  /* of them, seen so far */
    int            centred;                      /* 1: the map centred on him; 0: the whole map (an int: no padding) */
    int            switches;                     /* how many times FIRE switched it (the tests read it) */
    Uint8          known[LAB_TMM_ROWS][LAB_TMM_COLS];   /* 1: cell seen (floor in sight, or a wall beside it) */
} LabTilemapMinimap;

/* Makes the map from the seed, puts the walker in the first room and the
 * wanderers in the next ones, and shows what he sees from there. */
void lab_tilemap_minimap_start(LabTilemapMinimap *s, Uint64 seed);

/* One tick: MOVE walks him (sliding on walls), FIRE switches the map,
 * the wheel or up / down zooms it; the cells in his sight become known;
 * the wanderers walk and the camera follows. */
void lab_tilemap_minimap_update(LabTilemapMinimap *s, const LabTick *t);

/* The world under the camera, then the minimap and the help line. */
void lab_tilemap_minimap_draw(const LabTilemapMinimap *s, Renderer *r, float alpha, float time);

/* Walks to the first room not seen yet (then round them all), and
 * switches the map every few seconds. */
void lab_tilemap_minimap_bot(const LabTilemapMinimap *s, Input *in, Uint64 tick);
