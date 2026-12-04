/* =============================================================================
 * game/lab_ortho_pick.h: the ORTHO PICK lab: an orthographic view beside
 * perspective, and picking things with the pointer
 *
 * What it shows: a small board seen from above at a tilt, as a model table
 * or a tilted map is: a grid on the ground and pillars of different heights.
 * ALT (Shift, a right or two-finger click) switches the camera between
 * PERSPECTIVE and ORTHOGRAPHIC (render3d/view3d.h, view3_set_ortho): in
 * the orthographic view the far pillars are as big as the near ones and
 * the grid's lines stay parallel. The pointer is turned back into the
 * world (render3d/pick3d.h): a ring marks where its ray meets the ground,
 * the pillar under it lights up (the ray against each pillar's box, else
 * the pillar whose top is nearest the pointer on the screen), and FIRE
 * (Space, a click) selects it. The arrows turn and tilt the camera, the
 * wheel (two fingers on a trackpad) zooms, MOVE (WASD) slides the board.
 *
 * The state is fixed size with no pointers; the board itself is a static
 * const table in the .c file.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "core/math.h"
#include "input/input.h"
#include "render/renderer.h"
#include "render3d/math3d.h"
#include "game/lab_tick.h"

typedef struct LabOrthoPick {
    float yaw, prev_yaw;          /* the camera's compass turn, radians (prev_: last tick's, for smooth drawing) */
    float pitch, prev_pitch;      /* its tilt down from level, radians */
    float zoom, prev_zoom;        /* world units seen from the middle to the top of the screen */
    float pan_x, prev_pan_x;      /* the point looked at, on the ground: east */
    float pan_z, prev_pan_z;      /* and north */
    Vec2  pointer;                /* the pointer, game units (the screen's middle until the mouse moves) */
    Vec3  ground;                 /* where the pointer's ray meets the ground (when on_ground) */
    int   hover;                  /* the pillar under the pointer, -1: none */
    int   selected;               /* the pillar FIRE chose last, -1: none */
    int   selections;             /* how many times FIRE selected a pillar (the tests read it) */
    int   toggles;                /* how many times ALT switched the projection */
    float flash;                  /* 1 just after a selection, fading to 0 */
    bool  ortho;                  /* true: the orthographic camera */
    bool  on_ground;              /* the pointer's ray meets the ground in front of the camera */
    bool  hover_by_ray;           /* the hover came from the ray hitting a box (false: the nearest top) */
    bool  pointer_seen;           /* the mouse has moved (before that the pointer rests at the view's middle) */
    /* Four bools fill the last four bytes: no padding, so two states compare byte for byte. */
} LabOrthoPick;

/* Starts the lab: perspective, tilted, the board's middle in view. */
void lab_ortho_pick_start(LabOrthoPick *s, Uint64 seed);

/* One tick: the camera moves, ALT switches the projection, the pointer is picked, FIRE selects. */
void lab_ortho_pick_update(LabOrthoPick *s, const LabTick *t);

/* The board, the pillars (the hovered and selected lit), the ground ring, and the help lines. */
void lab_ortho_pick_draw(const LabOrthoPick *s, Renderer *r, float alpha, float time);

/* Sweeps the pointer over the board, selects now and then, switches the projection, turns and zooms. */
void lab_ortho_pick_bot(const LabOrthoPick *s, Input *in, Uint64 tick);
