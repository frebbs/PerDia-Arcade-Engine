/* =============================================================================
 * game/game_info.h: the program's name, where its files live, and its hooks
 *
 * The one place the engine asks "what are you called". The title screen,
 * the window title and the folder the saves go in all read it. The HOOKS
 * below are functions of the program's own that the engine calls because
 * they are named here (ARCHITECTURE.md lists every hook).
 *
 * The save names are the labs' own (perdia / perdia-labs): no other program
 * may use them, or the two would read each other's settings.
 * ============================================================================= */
#pragma once

#define GAME_NAME         "PERDIA LABS"                  /* the title screen's logo (the vector font: printable ASCII) */
#define GAME_TAGLINE      "EVERY ENGINE FEATURE ON ITS OWN"
#define GAME_WINDOW_NAME  "PerDia Labs"                  /* the window's title */
#define GAME_SAVE_ORG     "perdia"                    /* SDL pref path: the maker's folder ... */
#define GAME_SAVE_APP     "perdia-labs"                  /* ... and the program's: ~/.local/share/<org>/<app>/ */

/* The screens' nouns: a lab is the stage, and there is one "craft". */
#define GAME_WORD_WAVE    "LAB"
#define GAME_WORD_WAVES   "LABS"
#define GAME_WORD_CRAFT   "BENCH"

/* No GAME_MOUSE_LOOK on purpose (the engine asks only whether it is
 * defined): the pointer is free over the labs, and a lab reads its place
 * (Input.mouse_x / mouse_y, in the 1920 x 1080 screen's units) and the
 * wheel (Input.wheel). A lab may capture it for mouse-look while it is open
 * (LabTick.mouse_look): the engine asks GAME_MOUSE_LOOK_ON every tick of
 * play (game/world.c). */
#include <stdbool.h>
struct World;
bool labs_mouse_look(const struct World *w);
#define GAME_MOUSE_LOOK_ON labs_mouse_look

/* The launch screen's lines under the bench (game/ship.c): the labs fire no
 * shots, so they say what is on the bench instead (states/launch_lines.h). */
#include "states/launch_lines.h"   /* LAUNCH_LINE_LEN */
int labs_launch_lines(int ship, char lines[][LAUNCH_LINE_LEN], int max);
#define GAME_LAUNCH_LINES labs_launch_lines

/* The demo plays the one mode there is. */
#define GAME_DEMO_MODE    MODE_CLASSIC

/* Debug builds: PERDIA_LAB=<name> opens that lab and keeps it open (game/dev.c).
 * 'struct World;' only says the type exists: this header need not include
 * world.h to name a pointer to one. */
struct World;
void labs_dev_scene(struct World *w, int stage);
#define GAME_DEV_SCENE labs_dev_scene

/* EVT_LAB_SOUND plays the sound its value names, an SfxId: any lab can play
 * any sound, the engine's or the labs' own (game/sfx.def), with one event
 * and no line of its own in events.def or sounds.def (game/lab.c). The
 * hook is handed the event and the table's sound and volume; it may change
 * them, or return false for silence. The prototype needs SfxId, a whole
 * enum (C cannot announce an enum ahead as it can a struct), so
 * audio/sfx.h is included here. */
#include "audio/sfx.h"
struct GameEvent;
bool labs_sound_for_event(const struct GameEvent *e, SfxId *id, float *volume);
#define GAME_SOUND_FOR_EVENT labs_sound_for_event

/* In play, Backspace / pad B shut the lab list (and the panel of the
 * WANTS BACK lab) instead of pausing: the World answers who gets "back"
 * (states/play_back.h, game/world.c). Esc and Start still pause. */
#include "states/play_back.h"
GameBack world_wants_back(const struct World *w);
#define GAME_WANTS_BACK world_wants_back

/* The labs' GPU objects (game/lab_gpu.h): the engine calls this once
 * the GPU is idle at shutdown, so they are released before the device goes. 'struct SDL_GPUDevice;' only says the
 * type exists: a pointer to it needs no SDL header here. */
struct SDL_GPUDevice;
void labs_gpu_shutdown(struct SDL_GPUDevice *gpu);
#define GAME_GPU_SHUTDOWN labs_gpu_shutdown
