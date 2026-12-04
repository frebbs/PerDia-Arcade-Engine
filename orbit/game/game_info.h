/* =============================================================================
 * game/game_info.h: the game's name, where its files live, and its hooks
 *
 * The one place the engine asks the game "what are you called". The title screen,
 * the window title and the folder the saves go in all read it. Part of the
 * game manifest (the headers a game supplies to the engine).
 *
 * The HOOKS below are functions of the game's own that the engine calls when
 * they are named here (ARCHITECTURE.md lists them all). Each is declared
 * here, so the engine file that calls it sees its type.
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <stddef.h>   /* size_t */

#define GAME_NAME         "PERDIA ORBIT"                 /* the logo on the title screen (the vector font: printable ASCII) */
#define GAME_TAGLINE      "GUARD THE SPINDLE"          /* the line under it */
#define GAME_WINDOW_NAME  "PerDia Orbit"                 /* the window's title */
#define GAME_SAVE_ORG     "perdia"                    /* SDL pref path: the folder of the maker ...  */
#define GAME_SAVE_APP     "perdia-orbit"                 /* ... and the game: ~/.local/share/perdia/perdia-orbit/ */
#define GAME_WORD_CRAFT   "FIGHTER"                    /* the engine's screens: what the player chooses */

/* While a game is played the engine captures the pointer, and the mouse's
 * motion (Input.mouse_dx / mouse_dy) turns the fighter. */
#define GAME_MOUSE_LOOK   1

/* The game's own settings (game/settings.def) reach the World (game/world.c). */
struct World;
void orbit_apply_settings(struct World *w, const int *values);
#define GAME_APPLY_SETTINGS orbit_apply_settings

/* The launch screen's line of numbers about a fighter (game/ship.c). */
#include "states/launch_lines.h"   /* LAUNCH_LINE_LEN */
int orbit_launch_lines(int ship, char lines[][LAUNCH_LINE_LEN], int max);
#define GAME_LAUNCH_LINES orbit_launch_lines

/* The Bastion opens with the achievement DOCK MASTER (game/ship.c). */
const char *orbit_ship_achievement(int ship);
#define GAME_SHIP_ACHIEVEMENT orbit_ship_achievement

/* The screens' own layouts: the title's logo and menu on the left and a
 * turning Lancer on the right; the pause menu and the settings down the
 * same left column (game/title.c; the engine's ui/screen_layout.h). */
struct Renderer;       /* only named here: a pointer needs no more than the type's name, */
struct Art;            /* and this header is included everywhere and pulls in nothing */
struct ScreenLayout;
struct ScreenBox;
void orbit_screen_layout(int screen, struct ScreenLayout *layout);
void orbit_screen_draw(struct Renderer *r, const struct Art *art, int screen, int part_id, const struct ScreenBox *box, float time);
#define GAME_SCREEN_LAYOUT orbit_screen_layout
#define GAME_SCREEN_DRAW   orbit_screen_draw

/* Debug builds: PERDIA_ORBIT_VIEW and PERDIA_ARMS (game/dev.c). */
void orbit_dev_scene(struct World *w, int stage);
#define GAME_DEV_SCENE orbit_dev_scene

/* The game keeps score: the run's high-score entry and whether it counts
 * (GAME_SCORE_RUN), and the table's best for the HUD (GAME_SCORE_BEST),
 * both in game/world.c. Without GAME_SCORE_RUN a game has no high-score
 * tables at all. */
#include <stdbool.h>
struct World;
struct ScoreEntry;
bool world_score_run(const struct World *w, struct ScoreEntry *entry);
void world_score_best(struct World *w, int best);
#define GAME_SCORE_RUN  world_score_run
#define GAME_SCORE_BEST world_score_best
