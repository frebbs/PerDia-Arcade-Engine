/* =============================================================================
 * game/lab_fog2d.h: the FOG 2D lab, darkness with holes round lights
 *
 * What it shows: render/fog2d.h. A dark room bigger than the screen, full of
 * neon shapes, seen through a camera that follows the player (render/camera.h).
 * The player carries a lantern (WASD walks); two lamps stand still and a
 * third circles the room. Over the room lies fog2d_draw_darkness, one grid
 * of gradient quads for every light at once; the shapes on top are dimmed
 * by fog2d_light, so a shape far from every light is gone and one between
 * two lamps is lit by the brighter. FIRE makes the lights flicker (or stop),
 * the wheel (or the up / down arrows) changes the lantern's sight radius,
 * ALT zooms the camera out and back, to show the darkness stays put in the
 * world at any zoom. The bot walks a loop round the room, flickers, zooms
 * and turns the wheel.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL_stdinc.h>
#include "core/math.h"
#include "input/input.h"
#include "render/camera.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

/* The fixed lamps and the moving one, besides the player's lantern. */
enum { LAB_FOG2D_LAMPS = 3 };

typedef struct LabFog2d {
    Vec2   pos, prev_pos;      /* the player (and the lantern), world units; prev_: last tick's */
    Camera camera;             /* follows the player; its zoom eases towards 'zoom_target' */
    float  zoom_target;        /* 1, or zoomed out after ALT */
    float  sight;              /* the lantern's sight radius, world units (the wheel) */
    float  orbit, prev_orbit;  /* the moving lamp's angle round its circle, radians */
    int    flicker;            /* 1: the lights flicker (FIRE turns it on and off) */
    float  strength[LAB_FOG2D_LAMPS + 1];       /* each light's strength now: the lantern first, then the lamps */
    float  prev_strength[LAB_FOG2D_LAMPS + 1];  /* and last tick's */
    int    toggles;            /* how many times FIRE turned the flicker (the tests read it) */
} LabFog2d;

/* Starts the lab: the player in the middle of the room, steady lights. */
void lab_fog2d_start(LabFog2d *s, Uint64 seed);

/* One tick: walk, the camera follows, the lamp circles, FIRE / ALT / the wheel. */
void lab_fog2d_update(LabFog2d *s, const LabTick *t);

/* The room, its darkness, the dimmed shapes, the lights, and a line of help. */
void lab_fog2d_draw(const LabFog2d *s, Renderer *r, float alpha, float time);

/* Walks a loop of four corners, taps FIRE and ALT now and then, turns the wheel. */
void lab_fog2d_bot(const LabFog2d *s, Input *in, Uint64 tick);
