/* =============================================================================
 * core/words.h: the nouns the engine's screens use, which a game may change
 *
 * The engine's own screens (launch, high scores, name entry, statistics)
 * have to call two things something: a STAGE of the game ("WAVE 7") and the
 * thing the player CHOOSES to play as ("CRAFT"); the accessibility screen
 * explains its options in a few words of the game's (below). Those words came from the
 * shooters the engine grew out of; a game about rooms and heroes says so in
 * its game/game_info.h:
 *
 *     #define GAME_WORD_WAVE   "ROOM"
 *     #define GAME_WORD_WAVES  "ROOMS"
 *     #define GAME_WORD_CRAFT  "HERO"
 *
 * A game that defines none of them gets the words below. They are string
 * literals on purpose: C joins literals that stand side by side at compile
 * time, so "NEW " GAME_WORD_CRAFT ": %s" is ONE string ("NEW HERO: %s")
 * with no code run to build it. Use the vector font's characters only.
 * Macros only: no functions, nothing to own.
 *
 * Example (from rooms/game/game_info.h, and their use in src/systems/stats.c):
 *     #define GAME_WORD_WAVE    "ROOM"
 *     #define GAME_WORD_WAVES   "ROOMS"
 *     [STAT_BEST_WAVE] = { "best_wave", "FURTHEST " GAME_WORD_WAVE, STAT_BEST },
 * ============================================================================= */
#pragma once

#include "game/game_info.h"

#ifndef GAME_WORD_WAVE
#define GAME_WORD_WAVE "WAVE"       /* one stage: "WAVE 7" */
#endif
#ifndef GAME_WORD_WAVES
#define GAME_WORD_WAVES "WAVES"     /* several: "WAVES CLEARED" */
#endif
#ifndef GAME_WORD_CRAFT
#define GAME_WORD_CRAFT "CRAFT"     /* what the player chooses to play as */
#endif

/* The accessibility screen's notes (states/access.c): the line under its
 * menu that says what the selected option does. The defaults are an arcade
 * game's; a game whose flashes, colours or HUD are of another kind says so
 * in its own words, and turns off the rows that mean nothing to it with
 * GAME_ACCESS_NO_AUTOFIRE, GAME_ACCESS_NO_COLOUR_AID and
 * GAME_ACCESS_NO_HUD_SIZE (no function: the row is not shown; with
 * GAME_ACCESS_NO_AUTOFIRE the engine never calls world_apply_autofire, so
 * the game needs none). The speed note speaks of high scores only in a game
 * that keeps them (GAME_SCORE_RUN). */
#ifndef GAME_ACCESS_NOTE_FLASHING
#define GAME_ACCESS_NOTE_FLASHING  "SOFTER HIT FLASHES AND EXPLOSIONS - NO FAST BLINKING"
#endif
#ifndef GAME_ACCESS_NOTE_COLOUR_AID
#define GAME_ACCESS_NOTE_COLOUR_AID "ENEMY SHOTS AND DANGER MARKS STAND OUT BY SHAPE - NOT ONLY BY COLOUR"
#endif
#ifndef GAME_ACCESS_NOTE_SPEED
#ifdef GAME_SCORE_RUN
#define GAME_ACCESS_NOTE_SPEED     "THE WHOLE GAME RUNS SLOWER - SLOWED RUNS DO NOT SET A HI SCORE"
#else
#define GAME_ACCESS_NOTE_SPEED     "THE WHOLE GAME RUNS SLOWER"
#endif
#endif
#ifndef GAME_ACCESS_NOTE_AUTOFIRE
#define GAME_ACCESS_NOTE_AUTOFIRE  "FIRE IS HELD FOR YOU WHILE PLAYING"
#endif
#ifndef GAME_ACCESS_NOTE_HUD_SIZE
#define GAME_ACCESS_NOTE_HUD_SIZE  "BIGGER SCORE - LIVES AND POWER-UP TEXT IN GAME"
#endif
#ifndef GAME_ACCESS_NOTE_SHAKE
#define GAME_ACCESS_NOTE_SHAKE     "HOW HARD THE SCREEN SHAKES ON HITS AND EXPLOSIONS"
#endif
