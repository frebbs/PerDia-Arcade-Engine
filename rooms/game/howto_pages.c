/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY for the rooms game
 *
 * The screen itself is the engine's (states/howto.c); the pages are the
 * game's. The words may only use the characters the vector font has (printable ASCII: render/vecfont.h); a
 * test checks that.
 * ============================================================================= */

#include "states/howto.h"

/* 'static const': one table, built into the program, never changed. */
static const HowtoPage PAGES[] = {
    { "HOW TO PLAY", "A ROOM SEEN FROM ABOVE", { 0.3f, 0.9f, 1.0f, 1.0f }, 6, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "ARROWS OR WASD", "WALK EIGHT WAYS. WALLS STOP YOU" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "HOLD CTRL", "FIRE THE WAY YOU FACE. WALLS STOP SHOTS TOO" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, false, "CRAWLERS", "COME FOR YOU ROUND THE WALLS. ONE SHOT EACH" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "ONE TOUCH", "COSTS A LIFE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "CLEAR THE ROOM", "AND THE NEXT ONE OPENS" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "ESC", "PAUSE" },
    } },
    { "THE MOUSE", "POINT AND CLICK", { 1.0f, 0.85f, 0.3f, 1.0f }, 5, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "MOVE THE MOUSE", "THE HERO TURNS TO FACE THE POINTER" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "LEFT CLICK", "WALK THERE. HE FINDS THE WAY ROUND THE WALLS" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "RIGHT BUTTON", "FIRE AT THE POINTER" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "CHESTS", "IN ENDLESS AND DAILY. WALK ONTO ONE TO OPEN IT" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, false, "THE LOCKED CHEST", "FIND THE KEY. CARRY IT THERE" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
