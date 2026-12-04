/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY for this game
 *
 * The screen itself is the engine's (states/howto.c); the pages are the
 * game's. The words may only use the characters the vector font has
 * (printable ASCII: render/vecfont.h); a test checks that.
 * ============================================================================= */

#include "states/howto.h"

/* 'static const': one table, built into the program, never changed. */
static const HowtoPage PAGES[] = {
    { "CONTROLS", "KEYS AND WHAT THEY DO", { 0.3f, 0.9f, 1.0f, 1.0f }, 2, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "ARROWS OR WASD", "MOVE" },
        /* A KEYS row (HOWTO_KEYS_OF): prints the keys bound to the action now, after any rebinding. */
        { HOWTO_KEYS_OF(ACTION_MENU), { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "", "PAUSE" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
