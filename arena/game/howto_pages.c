/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY for the arena game
 *
 * The screen itself is the engine's (states/howto.c); the pages are the
 * game's. The words may only use the characters the vector font has (printable ASCII: render/vecfont.h); a
 * test checks that. The JUMP, FIRE and PAUSE rows are KEYS rows
 * (HOWTO_KEYS_OF): they print the keys the player has bound now.
 * ============================================================================= */

#include "states/howto.h"

/* 'static const': one table, built into the program, never changed. */
static const HowtoPage PAGES[] = {
    { "CONTROLS", "KEYS AND WHAT THEY DO", { 0.3f, 0.9f, 1.0f, 1.0f }, 6, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "LEFT AND RIGHT", "WALK. ARROWS OR A AND D" },
        { HOWTO_KEYS_OF(ACTION_JUMP), { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "", "JUMP" },   /* the keys bound now */
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "YOUR GUN", "POINTS THE WAY YOU PUSH: EIGHT WAYS. UP AIMS UP" },
        { HOWTO_KEYS_OF(ACTION_FIRE), { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "HOLD", "FIRE THE WAY THE GUN POINTS" },
        { HOWTO_KEYS_OF(ACTION_MENU), { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "", "PAUSE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "SETTINGS", "CONTROLS CHANGES THE KEYS. A GAMEPAD WORKS TOO" },
    } },
    { "THE ARENA", "WHO IS COMING AND WHAT THEY DROP", { 1.0f, 0.35f, 0.85f, 1.0f }, 6, {
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, false, "WALKERS", "COME OVER THE LAND FROM BOTH SIDES. ONE SHOT EACH" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.6f, 0.2f, 1.0f }, false, "FLYERS", "COME THROUGH THE AIR FROM WAVE 2. AIM UP" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "ONE TOUCH", "COSTS A LIFE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, false, "COMBO", "SHOOT THEM QUICKLY ONE AFTER ANOTHER TO SCORE MORE" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "S AND R", "PICKUPS: SPREAD FIRES THREE WAYS. RAPID FIRES FASTER" },
        { ART_COUNT, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "+", "A PICKUP WORTH POINTS" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
