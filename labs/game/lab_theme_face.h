/* =============================================================================
 * game/lab_theme_face.h: the THEME FACE lab: every screen's words in the
 * theme's face and layer (ui/theme.h, engine 0.56)
 *
 * What it shows: one screen's worth of words, drawn the ways the engine's
 * screens draw them: a heading and menu rows made as a screen's table makes
 * its parts (ui/screen_layout.h's screen_part, which takes the theme's face
 * and layer), a score table and a DEMO label drawn as a screen draws its own
 * words (screen_text). FIRE steps the theme through four looks: the arcade's
 * display face in the bloomed scene, the round face, the reading face on the
 * interface layer, and the real font on the interface layer (semibold
 * headings). Everything on the page changes together: no part is restyled
 * one by one.
 *
 * The state's rules are the labs' (game/lab_hello.h). The theme in use is
 * the engine's one static copy; the lab sets its look only while it draws
 * and puts the one before back, so leaving the lab leaves nothing changed.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

enum { LAB_THEME_FACE_LOOKS = 4 };

typedef struct LabThemeFace {
    int look;      /* which of the LAB_THEME_FACE_LOOKS looks the theme has */
    int presses;   /* how many times FIRE changed it (the tests read it) */
} LabThemeFace;

/* Starts the lab on the arcade's look (the default theme's). */
void lab_theme_face_start(LabThemeFace *s, Uint64 seed);

/* One tick: FIRE goes on to the next look. */
void lab_theme_face_update(LabThemeFace *s, const LabTick *t);

/* The page of words, in the state's look. */
void lab_theme_face_draw(const LabThemeFace *s, Renderer *r, float alpha, float time);

/* Taps FIRE every two seconds. */
void lab_theme_face_bot(const LabThemeFace *s, Input *in, Uint64 tick);
