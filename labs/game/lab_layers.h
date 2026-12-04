/* =============================================================================
 * game/lab_layers.h: the LAYERS lab: the interface drawn after the bloom
 *
 * What it shows: render/layer.h. A bright neon ring turns behind two
 * panels of words. The left panel is drawn in the SCENE, as every HUD was
 * up to now: its words bloom with the ring and are graded with it. The
 * right panel is drawn in the interface's layer, over the finished picture:
 * no bloom, round corners with a one-pixel rim, sharp at the window's own
 * pixels (make the window large, or small, to see it). A caption at the
 * bottom is in the SHOW layer, the one made for a recording.
 *
 * FIRE moves the right panel between the layers (interface, scene), to see
 * the same calls drawn both ways. A recording of this lab (PERDIA_SNAP) takes
 * the scene alone unless PERDIA_SNAP_HUD says otherwise (core/snap.h).
 *
 * The state follows the labs' rules (game/lab_hello.h): fixed size, no
 * pointer it owns, changed only by start and update.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

typedef struct LabLayers {
    float spin, prev_spin;   /* the ring's turn, radians (prev_: last tick's, for smooth drawing) */
    bool  in_scene;          /* the right panel is drawn in the scene too (FIRE swaps) */
    int   presses;           /* how many times FIRE swapped it (the tests read it) */
} LabLayers;

/* Starts the lab: the right panel in the interface's layer. */
void lab_layers_start(LabLayers *s, Uint64 seed);

/* One tick: the ring turns; FIRE moves the right panel to the other layer. */
void lab_layers_update(LabLayers *s, const LabTick *t);

/* The ring, the two panels and the caption, each in its layer. */
void lab_layers_draw(const LabLayers *s, Renderer *r, float alpha, float time);

/* Taps FIRE now and then. */
void lab_layers_bot(const LabLayers *s, Input *in, Uint64 tick);
