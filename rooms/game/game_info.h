/* =============================================================================
 * game/game_info.h: the game's name and where its files live
 *
 * The one place the engine asks the game "what are you called". The title
 * screen, the window title and the folder the saves go in all read it. Part
 * of the game manifest (the headers a game supplies to the engine).
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress. Changing them after a game is out hides the players' old
 * files (they stay on disk, under the old folder).
 * ============================================================================= */
#pragma once

#define GAME_NAME         "PERDIA ROOMS"           /* the logo on the title screen (the vector font: printable ASCII); a working name */
#define GAME_TAGLINE      "CLEAR THE ROOM"       /* the line under it */
#define GAME_WINDOW_NAME  "PerDia Rooms"           /* the window's title */
#define GAME_SAVE_ORG     "perdia"              /* SDL pref path: the folder of the maker ...  */
#define GAME_SAVE_APP     "perdia-rooms"           /* ... and the game: ~/.local/share/perdia/perdia-rooms/ */

/* The engine's screens call a stage a WAVE and the player's choice a CRAFT
 * unless the game says otherwise (core/words.h). Here they are rooms and heroes. */
#define GAME_WORD_WAVE    "ROOM"
#define GAME_WORD_WAVES   "ROOMS"
#define GAME_WORD_CRAFT   "HERO"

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
