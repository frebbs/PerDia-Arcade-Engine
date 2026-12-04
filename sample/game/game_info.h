/* =============================================================================
 * game/game_info.h: the game's name and where its files live
 *
 * The one place the engine asks the game "what are you called". The title screen,
 * the window title and the folder the saves go in all read it. Part of the
 * game manifest (the headers a game supplies to the engine).
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress. Changing them after a game is out hides the players' old
 * files (they stay on disk, under the old folder).
 * ============================================================================= */
#pragma once

#define GAME_NAME         "PERDIA SAMPLE"          /* the logo on the title screen (the vector font: printable ASCII) */
#define GAME_TAGLINE      "MOVE AND SHOOT"       /* the line under it */
#define GAME_WINDOW_NAME  "PerDia Sample"          /* the window's title */
#define GAME_SAVE_ORG     "perdia"              /* SDL pref path: the folder of the maker ...  */
#define GAME_SAVE_APP     "perdia-sample"          /* ... and the game: ~/.local/share/perdia/perdia-sample/ */

/* HOW TO PLAY draws the craft and the pod as their vector shapes while
 * their images are not there (game/howto_pages.c; states/howto.h). The
 * structs are only named here ('struct Renderer;' would do): this header
 * is included everywhere and pulls in nothing. */
#include <stdbool.h>
struct Renderer;
struct HowtoRow;
#define GAME_HOWTO_PICTURE sample_howto_picture
bool sample_howto_picture(struct Renderer *r, const struct HowtoRow *row, float x, float y, float size, float time);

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
