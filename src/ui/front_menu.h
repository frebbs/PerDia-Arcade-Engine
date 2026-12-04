/* =============================================================================
 * ui/front_menu.h: the title's menu as a table, and where each choice leads
 *
 * The FRONT END is what a player sees before playing: the title's menu and
 * the screens it opens. Out of the box it is an arcade run's:
 *
 *     PLAY  HOW TO PLAY  HIGH SCORES  ACHIEVEMENTS  SETTINGS  QUIT
 *
 * with PLAY opening the launch screen (mode, difficulty, craft), and a game
 * over asking for initials and showing the high scores. A story game wants
 * NEW GAME, CONTINUE, LOAD (and in a Debug build CHAPTERS), straight into
 * play, with no launch screen, no high scores and no name entry. This
 * module lets a game choose, while the engine keeps its screens.
 *
 * THE TABLE: a FrontMenu is the title's rows, each a FrontItem of words, an
 * optional value on the right ("SCENE 1.3") and an ACTION id. Actions below
 * FRONT_ACTION_GAME are the engine's own (PLAY, HOW TO PLAY...); a game's
 * own start at FRONT_ACTION_GAME (FRONT_ACTION_GAME + 0, + 1...).
 *
 * THE ROUTE: choosing a row turns its action into a FrontRoute, what the
 * title does: start play, open one of the engine's screens, quit, or
 * nothing. front_route is that decision, a PURE function: the engine's
 * actions have fixed routes (bent by the FrontFlags: PLAY with no launch
 * screen starts play at once); a game's action takes the route its hook
 * answered, checked against the same flags. The title (states/title.c) and
 * the story_frontend lab both call it, and tests/test_front.c drives it.
 *
 * A GAME-DRAWN SCREEN (a LOAD list, a chapter list) is not an engine state:
 * the engine's screens are its own (states/state.h). The route is PLAY,
 * with the game's GameSetup asking its World to open that screen first;
 * the World draws it and starts the story from it. Decided 2026-12-01: a
 * game supplies no states, so its own screens live in its World.
 *
 * THE HOOKS (game/game_info.h, all optional; ARCHITECTURE.md lists them):
 *   GAME_FRONT_MENU(menu, flags)       fills the title's rows; handed
 *                                      today's rows (front_menu_default),
 *                                      it may add to them or clear them
 *   GAME_FRONT_CHOSEN(action, setup)   a game's action was chosen: returns
 *                                      its route; for FRONT_ROUTE_PLAY it
 *                                      changes the GameSetup it is handed
 *                                      (filled as PLAY would start)
 *   GAME_FRONT_NO_LAUNCH               (no function) PLAY starts at once
 *   (no GAME_SCORE_RUN)                the game keeps no score: no HIGH
 *                                      SCORES row, no hi-score line, no
 *                                      name entry (FrontFlags.no_scores)
 *   GAME_FRONT_NO_DEMO                 (no function) an idle title stays
 * A game naming none of them has exactly the arcade front end above.
 *
 * Ownership: plain data. A FrontMenu holds its words in arrays inside it
 * (no pointers), so copying it copies everything, and the strings handed
 * to front_menu_add may go away after the call. Nothing is allocated.
 *
 * Example (from labs/game/lab_story_frontend.c):
 *     front_menu_clear(&s->menu);
 *     if (s->has_save) front_menu_add(&s->menu, "CONTINUE", SAVE_LABEL, STORY_CONTINUE);
 *     front_menu_add(&s->menu, "NEW GAME", "", STORY_NEW);
 *     front_menu_add(&s->menu, "LOAD", s->has_save ? "1 SAVE" : "NO SAVES", STORY_LOAD);
 *     front_menu_add(&s->menu, "CHAPTERS", "DEBUG", STORY_CHAPTERS);
 *     front_menu_add(&s->menu, "HOW TO PLAY", "", FRONT_ACTION_HOWTO);
 *     front_menu_add(&s->menu, "SETTINGS", "", FRONT_ACTION_SETTINGS);
 *     front_menu_add(&s->menu, "QUIT", "", FRONT_ACTION_QUIT);
 *     // on FIRE (story_answer is what the game's GAME_FRONT_CHOSEN would answer):
 *     const int action = front_menu_action(&s->menu, s->cursor);
 *     const FrontRoute answer = action >= FRONT_ACTION_GAME ? story_answer(action, s->has_save, &s->opening) : FRONT_ROUTE_NONE;
 *     s->route = front_route(action, &STORY_FLAGS, answer);
 * ============================================================================= */
#pragma once

#include <stdbool.h>

/* Capacities (not tuning): at most FRONT_MENU_MAX rows; a row's words hold
 * at most FRONT_WORDS_LEN - 1 characters and its value FRONT_VALUE_LEN - 1
 * (longer ones are cut), plus the '\0' that ends each. */
enum { FRONT_MENU_MAX = 10, FRONT_WORDS_LEN = 32, FRONT_VALUE_LEN = 40 };

/* The engine's actions, and where the game's begin. The numbers are only
 * names: a game never stores them in a file. */
typedef enum FrontAction {
    FRONT_ACTION_PLAY,           /* PLAY: the launch screen, or play at once with GAME_FRONT_NO_LAUNCH */
    FRONT_ACTION_HOWTO,          /* HOW TO PLAY */
    FRONT_ACTION_SCORES,         /* HIGH SCORES (nothing for a game without GAME_SCORE_RUN) */
    FRONT_ACTION_ACHIEVEMENTS,   /* ACHIEVEMENTS (the title shows the count on the right) */
    FRONT_ACTION_SETTINGS,       /* SETTINGS */
    FRONT_ACTION_QUIT,           /* QUIT (Esc on the title jumps to this row) */
    FRONT_ACTION_GAME = 100,     /* the game's first own action; GAME_FRONT_CHOSEN answers for these */
} FrontAction;

/* What choosing a row does. */
typedef enum FrontRoute {
    FRONT_ROUTE_NONE,            /* nothing (the "denied" sound): an unknown action, or one the flags turn off */
    FRONT_ROUTE_PLAY,            /* start play now, with the GameSetup (the game's hook may have changed it) */
    FRONT_ROUTE_LAUNCH,          /* the engine's launch screen */
    FRONT_ROUTE_HOWTO,           /* the engine's HOW TO PLAY */
    FRONT_ROUTE_SCORES,          /* the engine's high-score tables */
    FRONT_ROUTE_ACHIEVEMENTS,    /* the engine's achievements */
    FRONT_ROUTE_SETTINGS,        /* the engine's settings */
    FRONT_ROUTE_QUIT,            /* quit the program */
    FRONT_ROUTE_COUNT            /* how many there are (not a route) */
} FrontRoute;

/* The parts of the arcade front end a game turns off (from its
 * GAME_FRONT_NO_* macros: app_front_flags, core/app.h). All false: today's
 * front end. */
typedef struct FrontFlags {
    bool no_launch;   /* PLAY starts play at once; no route leads to the launch screen */
    bool no_scores;   /* no high-score tables: no row for them, no hi-score line, no name entry after a game */
    bool no_demo;     /* an idle title never starts the attract-mode demo */
} FrontFlags;

/* One row of the title's menu. */
typedef struct FrontItem {
    char words[FRONT_WORDS_LEN];   /* the row's words, "NEW GAME" */
    char value[FRONT_VALUE_LEN];   /* the words on its right ("SCENE 1.3"), "" for none */
    int  action;                   /* a FrontAction, or the game's own (FRONT_ACTION_GAME and up) */
} FrontItem;

/* The title's rows, top to bottom. A plain value. */
typedef struct FrontMenu {
    FrontItem items[FRONT_MENU_MAX];
    int       count;               /* rows in use: items[0 .. count-1] */
} FrontMenu;

/* Empties the menu (every row and word cleared). */
void front_menu_clear(FrontMenu *m);

/* Adds a row at the bottom: 'words' and 'value' are copied in (either may
 * be NULL: ""). Returns false, adding nothing, when the menu is full. */
bool front_menu_add(FrontMenu *m, const char *words, const char *value, int action);

/* Clears the menu and fills it with the arcade front end's rows, as the
 * title has always had them: PLAY, HOW TO PLAY, HIGH SCORES, ACHIEVEMENTS,
 * SETTINGS, QUIT; without HIGH SCORES when 'flags' says no_scores ('flags'
 * may be NULL: none). */
void front_menu_default(FrontMenu *m, const FrontFlags *flags);

/* The first row whose action is 'action', or -1 if none. */
int front_menu_find(const FrontMenu *m, int action);

/* Row 'row''s action, or -1 for a row that is not there. */
int front_menu_action(const FrontMenu *m, int row);

/* Where choosing 'action' leads (pure: the same arguments, the same
 * answer). The engine's actions have their own routes: PLAY the launch
 * screen (with no_launch: play), HIGH SCORES the tables (with no_scores:
 * nothing), and so on. A game's action (FRONT_ACTION_GAME and up) leads
 * where 'game_answer' says (its GAME_FRONT_CHOSEN hook's answer), held to
 * the same flags: LAUNCH with no_launch becomes PLAY, SCORES with no_scores
 * becomes NONE, a value out of range NONE. Any other action is NONE.
 * 'flags' may be NULL: none. */
FrontRoute front_route(int action, const FrontFlags *flags, FrontRoute game_answer);

/* The route's name for a log line or a lab ("PLAY", "LAUNCH SCREEN"...);
 * "NOTHING" for NONE or a value out of range. The string is static. */
const char *front_route_name(FrontRoute route);
