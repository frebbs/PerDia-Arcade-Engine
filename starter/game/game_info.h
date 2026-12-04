/* =============================================================================
 * game/game_info.h: the game's name and where its files live
 *
 * The one place the engine asks the game "what are you called". The title
 * screen, the window title and the folder the saves go in all read it.
 * Optional hooks (ARCHITECTURE.md: "Optional hooks") are named here too.
 *
 * EVERY GAME NEEDS ITS OWN SAVE NAMES: two games with the same GAME_SAVE_ORG
 * and GAME_SAVE_APP would read and overwrite each other's settings, scores
 * and progress. Changing them after a game is out hides the players' old
 * files (they stay on disk, under the old folder).
 * ============================================================================= */
#pragma once

/* The logo and tagline use the vector font: printable ASCII. */
#define GAME_NAME         "PERDIA STARTER"        /* the logo on the title screen */
#define GAME_TAGLINE      "A NEW GAME"          /* the line under it */
#define GAME_WINDOW_NAME  "PerDia Starter"        /* the window's title */
#define GAME_SAVE_ORG     "perdia"             /* SDL pref path: the folder of the maker ... */
#define GAME_SAVE_APP     "perdia-starter-game"   /* ... and of the game: ~/.local/share/<org>/<app>/ */

/* Optional: `#define GAME_RENDER_NATIVE 1` makes RENDER start on NATIVE (the window's own pixels, sharp on HiDPI
 * and 4K) for new players, instead of 1080P. Only the default: a saved choice and Settings still win. */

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
