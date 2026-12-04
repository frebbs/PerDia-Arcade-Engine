/* =============================================================================
 * game/howto_pages.c: the words of HOW TO PLAY for PerDia Orbit
 *
 * The screen itself is the engine's (states/howto.c); the pages are the game's.
 * The words may only use the characters the vector font has (printable ASCII: render/vecfont.h); a test checks.
 * ============================================================================= */

#include "states/howto.h"

#define KEYS { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f }, false
#define WHITE { 1.0f, 1.0f, 1.0f, 1.0f }

static const HowtoPage PAGES[] = {
    { "FLYING", "THE MOUSE TURNS THE NOSE", { 0.3f, 0.9f, 1.0f, 1.0f }, 7, {
        { ART_COUNT, KEYS, "MOUSE", "TURN AND PITCH. LEFT BUTTON FIRES. RIGHT BUTTON BOOSTS" },
        { ART_COUNT, KEYS, "W / S", "THRUST AND BRAKE. A PAD: THE TRIGGERS. HALF A PULL IS HALF" },
        { ART_COUNT, KEYS, "A / D", "SLIDE LEFT AND RIGHT" },
        { ART_COUNT, KEYS, "Q / E", "ROLL. THE ARROWS TURN TOO" },
        { ART_COUNT, KEYS, "SHIFT", "THE AFTERBURNER WHILE IT LASTS" },
        { ART_COUNT, KEYS, "WHEEL OR 1 - 4", "CHOOSE A WEAPON" },
        { ART_COUNT, KEYS, "SETTINGS", "MOUSE SPEED. INVERT PITCH. CHASE OR COCKPIT VIEW" },
    } },
    { "THE SPINDLE", "THE STATION YOU GUARD", { 1.0f, 0.35f, 0.85f, 1.0f }, 4, {
        { ART_BOMBER, WHITE, { 0.85f, 0.35f, 1.0f, 1.0f }, true, "BOMBERS", "THEY DIVE AT THE RING AND SEED THE SWARM. STOP THEM FIRST" },
        { ART_COUNT, KEYS, "THE SWARM", "IT SPREADS OVER THE HULL. SHOOT IT OFF THE RING" },
        { ART_CELL, WHITE, { 0.4f, 1.0f, 0.8f, 1.0f }, false, "POWER CELLS", "SMALL ROCKS LEAVE THEM. FLY INTO ONE TO CARRY IT" },
        { ART_COUNT, KEYS, "THE DOCK", "FLY THROUGH THE HUB WITH CELLS: EACH ONE SCRUBS THE HULL" },
    } },
    { "FOES AND ARMS", "WHAT IS OUT THERE", { 1.0f, 0.3f, 0.3f, 1.0f }, 6, {
        { ART_RAIDER, WHITE, { 1.0f, 0.25f, 0.35f, 1.0f }, false, "RAIDERS", "THEY HUNT YOU AND FIRE WHERE YOU WILL BE" },
        { ART_MINE, WHITE, { 1.0f, 0.85f, 0.2f, 1.0f }, false, "MINES", "THEY ARM WHEN YOU COME NEAR. KEEP GOING OR SHOOT FIRST" },
        { ART_COUNT, KEYS, "THE LOCK", "HOLD A FOE IN THE NOSE: THE BRACKETS CLOSE. THE RING SHOWS THE LEAD" },
        { ART_CRATE, WHITE, { 1.0f, 0.7f, 0.25f, 1.0f }, false, "CRATES", "ROUNDS FOR A WEAPON. A FULL ONE GOES UP A LEVEL" },
        { ART_COUNT, KEYS, "FAN SEEKER FLAK", "A SPREAD. A MISSILE FOR THE LOCKED FOE. A SHELL THAT BURSTS AT IT" },
        { ART_COUNT, KEYS, "THE SHIELD", "IT TAKES THE HITS AND COMES BACK. WITH NONE LEFT A HIT IS A LIFE" },
    } },
};

const HowtoPage *game_howto_pages(int *count)
{
    *count = (int)(sizeof PAGES / sizeof PAGES[0]);   /* bytes of the table / bytes of one page */
    return PAGES;   /* the array's name turns into a pointer to its first page */
}
