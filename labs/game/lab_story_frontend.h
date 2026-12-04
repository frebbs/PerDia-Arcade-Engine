/* =============================================================================
 * game/lab_story_frontend.h: the STORY FRONT END lab (ui/front_menu.h)
 *
 * What it shows: the title menu a story game would declare, and where each
 * choice leads. The real title is an engine screen (states/title.c), so
 * this lab holds a story's FrontMenu of its own (CONTINUE when there is a
 * save, NEW GAME, LOAD, CHAPTERS for a Debug build, then the engine's
 * HOW TO PLAY, SETTINGS and QUIT) and routes a choice through the same
 * pure front_route the title uses, with a story's flags (no launch screen,
 * no high scores, no demo). Instead of doing it, it says what the title
 * would do: "WOULD START PLAY: A NEW GAME", "WOULD START PLAY: THE WORLD
 * OPENS ITS LOAD SCREEN", "WOULD OPEN THE ENGINE SCREEN: SETTINGS"...
 * On the right, the arcade front end every game has without the hooks
 * (front_menu_default), each row with its route, for comparison.
 *
 * Controls: up / down (the arrows, W / S, the wheel or the pointer) move
 * the marker; FIRE (Space, a click) chooses; ALT (Shift, right click)
 * puts a save on the disk or takes it away, so CONTINUE comes and goes and
 * LOAD finds something or nothing. The labs program's own front end stays
 * the arcade one: it is not a story game.
 *
 * The state is plain data: the FrontMenu keeps its words in arrays inside
 * it, so nothing is owned or pointed at.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "ui/front_menu.h"
#include "game/lab_tick.h"

typedef struct LabStoryFrontend {
    FrontMenu  menu;         /* the story's rows, rebuilt when the save comes or goes */
    int        cursor;       /* the row the marker is on */
    float      prev_y;       /* last tick's up / down push: a held key steps once */
    bool       has_save;     /* a save is on the disk (ALT): CONTINUE shows, LOAD finds one */
    int        last_action;  /* the last row chosen's action, -1 before any */
    FrontRoute route;        /* where it led (front_route) */
    int        opening;      /* what the story's setup asked the World to open (STORY_OPEN_*, the .c) */
    int        choices;      /* how many choices were made (the tests read it) */
    float      flash;        /* 1 just after a choice, fading to 0 */
} LabStoryFrontend;

/* Starts the lab: no save yet, the marker on NEW GAME, nothing chosen. */
void lab_story_frontend_start(LabStoryFrontend *s, Uint64 seed);

/* One tick: up / down move, FIRE routes the row, ALT toggles the save. */
void lab_story_frontend_update(LabStoryFrontend *s, const LabTick *t);

/* The story menu on the left with the last choice's route under it, the
 * arcade default on the right. */
void lab_story_frontend_draw(const LabStoryFrontend *s, Renderer *r, float alpha, float time);

/* Walks the menu: a step down, a choice, now and then the save toggled. */
void lab_story_frontend_bot(const LabStoryFrontend *s, Input *in, Uint64 tick);
