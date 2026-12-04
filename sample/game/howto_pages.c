/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY for the sample game
 *
 * The screen itself is the engine's (states/howto.c); the pages are the game's.
 * The words may only use the characters the vector font has (printable ASCII: render/vecfont.h); a test checks
 * that.
 *
 * The keys on the controls page are the player's own: a KEYS row
 * (HOWTO_KEYS_OF) prints what is bound to its action now. The sprites of the
 * second page are drawn by sample_howto_picture as the game draws them
 * (the craft's hull, the pod's diamond) while there are no image files.
 * ============================================================================= */

#include "states/howto.h"
#include "game/game_info.h"   /* sample_howto_picture's declaration */
#include "game/ship.h"        /* ship_draw: the craft's vector hull */
#include "render/neon.h"      /* neon_poly */

#include <SDL3/SDL.h>         /* SDL_sinf */

/* Colours used by several rows. Macros, not 'static const Color': a static
 * table's initializer must be a constant expression, and C does not count a
 * const variable as one (GCC accepts it as an extension, Clang does not). */
#define WHITE { 1.0f, 1.0f, 1.0f, 1.0f }
#define GOLD  { 1.0f, 0.85f, 0.3f, 1.0f }

/* 'static const': one table, built into the program, never changed. */
static const HowtoPage PAGES[] = {
    { "CONTROLS", "KEYS AND WHAT THEY DO", { 0.3f, 0.9f, 1.0f, 1.0f }, 4, {
        { ART_COUNT, WHITE, GOLD, false, "ARROWS OR WASD", "MOVE THE SHIP" },
        { HOWTO_KEYS_OF(ACTION_FIRE), WHITE, GOLD, false, "HOLD", "FIRE" },   /* "HOLD LEFT CTRL OR Z", as bound now */
        { HOWTO_KEYS_OF(ACTION_MENU), WHITE, GOLD, false, "", "PAUSE" },
        { ART_COUNT, WHITE, GOLD, false, "SETTINGS", "CONTROLS CHANGES THE KEYS. A GAMEPAD WORKS TOO" },
    } },
    { "THE GAME", "WHAT IS ON THE SCREEN", { 1.0f, 0.35f, 0.85f, 1.0f }, 3, {
        { ART_SHIP_A, { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.3f, 0.9f, 1.0f, 1.0f }, false, "YOUR SHIP", "IT FLIES IN THE BAND AT THE BOTTOM AND FIRES UP" },
        { ART_POD, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.35f, 0.85f, 1.0f }, false, "POD", "ONE SHOT DESTROYS IT. DO NOT LET IT TOUCH YOU" },
        { ART_POD, { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false, "COMBO", "SHOOT PODS QUICKLY ONE AFTER ANOTHER TO SCORE MORE" },
    } },
};

/* GAME_HOWTO_PICTURE (game/game_info.h): a row's shape while its image is
 * missing. 'row' is BORROWED from PAGES above. True: drawn; false: the
 * screen draws its dot. */
bool sample_howto_picture(Renderer *r, const HowtoRow *row, float x, float y, float size, float time)
{
    const Vec2 c = vec2(x, y);
    if (row->icon == ART_SHIP_A) {
        ship_draw(r, NULL, SHIP_BALANCED, c, size * 0.8f, 0.0f, 1.0f);   /* NULL art: the vector hull */
        return true;
    }
    if (row->icon == ART_POD) {
        /* The pod's diamond, as world_draw.c draws it, pulsing gently. */
        const float half = size * 0.4f, pulse = 0.85f + 0.15f * SDL_sinf(time * 5.0f);
        const Vec2 shape[4] = { { 0, -half }, { half * 0.8f, 0 }, { 0, half }, { -half * 0.8f, 0 } };
        neon_poly(r, shape, 4, c, 3.0f, color_scale(row->color, pulse));
        return true;
    }
    return false;
}

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
