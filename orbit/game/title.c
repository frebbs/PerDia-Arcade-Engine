/* =============================================================================
 * game/title.c: PerDia Orbit's own screens: the title, the pause menu and the
 * settings
 *
 * Every screen of the engine is a table of parts (ui/screen_layout.h) that
 * a game may change through two hooks named in game/game_info.h. PerDia Orbit
 * uses both, as the example of how:
 *   orbit_screen_layout (GAME_SCREEN_LAYOUT) is handed each screen's default
 *     table when the screen opens. It changes three and leaves the rest:
 *       the TITLE: the logo and the menu to the left third
 *         (ui/title_layout.h's title_layout_left), and a part of its own,
 *         a GAME part, on the right;
 *       the PAUSE menu: down the same left column, its veil over that
 *         column only and no panel, so the frozen flight stays in view on
 *         the right;
 *       the SETTINGS: the heading and the rows down the left, the station
 *         of the menus' backdrop on the right.
 *   orbit_screen_draw (GAME_SCREEN_DRAW) draws the title's GAME part: the
 *     Lancer, turning slowly, from a camera of its own in the middle of the
 *     box the layout gives the part.
 * The station and the stars behind are the menus' backdrop as before
 * (game/backdrop.c): the BACKDROP part is left as it was.
 *
 * Nothing is kept: both functions only read what they are handed (the
 * layout is the engine's, changed in place; the mesh and palette are
 * constant tables in game/shapes.c).
 * ============================================================================= */

#include "game/game_info.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "game/shapes.h"
#include "game/ship.h"
#include "render3d/mesh3d_oriented.h"
#include "render3d/orient3d.h"
#include "render3d/view3d.h"
#include "ui/title_layout.h"

enum { PART_FIGHTER = 1 };   /* the id of the game's one part: GAME_SCREEN_DRAW is told it */

/* The title's numbers: screen units, radians and seconds. */
static const float FIGHTER_X    = 330.0f;   /* the fighter's box: its middle, right and up from the screen's centre ... */
static const float FIGHTER_Y    = -60.0f;
static const float FIGHTER_BOX  = 620.0f;   /* ... and its side */
static const float FIGHTER_TURN = 0.5f;     /* its turn, radians a second */
static const float FIGHTER_FILL = 0.3f;     /* the fighter's height as a share of the box's */

/* The left column the three screens share: title_layout_left's. */
static const float COLUMN_X      = 120.0f;   /* its left edge: words start here */
static const float COLUMN_W      = 640.0f;   /* a valued row's width */
static const float HEADING_Y     = 150.0f;   /* a screen's name: its top and its capitals' height */
static const float HEADING_SIZE  = 84.0f;
static const float PAUSE_VEIL_W  = 820.0f;   /* the pause menu's veil: the column and a margin, the screen's whole height */
static const float PAUSE_VEIL    = 0.62f;    /* how dark it is, 0..1 */
static const float PAUSE_ROW     = 62.0f;    /* a pause row's height */
static const float SETTINGS_TOP  = 290.0f;   /* the settings' first row */
static const float HINT_UP       = 56.0f;    /* a hint's top, up from the screen's bottom */
static const float HINT_SIZE     = 18.0f;

/* Moves the first part of 'kind' to 'anchor' plus (x, y), lined up to suit
 * the anchor, and returns it for the caller to set more; NULL if the table
 * has no such part (a later engine may drop one: nothing then happens). */
static ScreenPart *put(ScreenLayout *l, ScreenPartKind kind, HudAnchor anchor, float x, float y)
{
    ScreenPart *p = screen_layout_part(l, kind, -1);
    if (p == NULL) return NULL;
    p->anchor = anchor;
    p->offset = vec2(x, y);
    p->align = hud_align(anchor);
    return p;
}

/* The title: the engine's left layout, and the fighter on the right. */
static void title_layout(ScreenLayout *layout)
{
    title_layout_left(layout);
    ScreenPart fighter = screen_part(SCREEN_PART_GAME, PART_FIGHTER, HUD_CENTRE, vec2(FIGHTER_X, FIGHTER_Y), 0.0f);
    fighter.width = FIGHTER_BOX;
    fighter.height = FIGHTER_BOX;
    screen_layout_add(layout, &fighter);
}

/* The pause menu: its heading and rows down the left column. The veil is
 * given a size, so it darkens only its box (a part with a box has its
 * place in the box's MIDDLE); the panel is taken away. */
static void pause_layout(ScreenLayout *layout)
{
    ScreenPart *p = put(layout, SCREEN_PART_VEIL, HUD_MIDDLE_LEFT, PAUSE_VEIL_W * 0.5f, 0.0f);
    if (p != NULL) {
        p->width = PAUSE_VEIL_W;
        p->height = (float)GAME_HEIGHT;
        p->words.color.a = PAUSE_VEIL;
    }
    screen_layout_remove(layout, screen_layout_find(layout, SCREEN_PART_PANEL, -1));   /* (no such part: nothing removed) */
    p = put(layout, SCREEN_PART_HEADING, HUD_TOP_LEFT, COLUMN_X, HEADING_Y);
    if (p != NULL) p->size = HEADING_SIZE;
    /* A middle anchor: the offset names the block's MIDDLE, whatever its rows. */
    p = put(layout, SCREEN_PART_MENU, HUD_MIDDLE_LEFT, COLUMN_X, 40.0f);
    if (p != NULL) p->height = PAUSE_ROW;
}

/* The settings: the same column. The rows keep the height and size the
 * engine worked out for this game's number of rows. */
static void settings_layout(ScreenLayout *layout)
{
    ScreenPart *p = put(layout, SCREEN_PART_HEADING, HUD_TOP_LEFT, COLUMN_X, HEADING_Y);
    if (p != NULL) p->size = HEADING_SIZE;
    p = put(layout, SCREEN_PART_MENU, HUD_TOP_LEFT, COLUMN_X, SETTINGS_TOP);
    if (p != NULL) p->width = COLUMN_W;
    p = put(layout, SCREEN_PART_HINT, HUD_BOTTOM_LEFT, COLUMN_X, -HINT_UP);
    if (p != NULL) p->size = HINT_SIZE;
}

void orbit_screen_layout(int screen, ScreenLayout *layout)
{
    /* The hook is asked for every screen: the ones not named keep the engine's table. */
    switch (screen) {
    case SCREEN_TITLE:    title_layout(layout); break;
    case SCREEN_PAUSE:    pause_layout(layout); break;
    case SCREEN_SETTINGS: settings_layout(layout); break;
    default:              break;
    }
}

void orbit_screen_draw(Renderer *r, const Art *art, int screen, int part_id, const ScreenBox *box, float time)
{
    (void)art;   /* the fighter here is its mesh, whatever pictures are loaded */
    if (screen != SCREEN_TITLE || part_id != PART_FIGHTER) return;
    /* A camera of its own whose picture's middle is the box's: above and
     * behind the fighter, as the launch screen's (game/ship.c). */
    const Vec2 mid = vec2(box->x + box->w * 0.5f, box->y + box->h * 0.5f);
    View3 v;
    const float depth = 9.0f;
    view3_init(&v, vec3(0.0f, depth * 0.35f, -depth), 0.0f, 0.35f, 0.6f, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT), mid, 0.5f);
    const float scale = box->h * FIGHTER_FILL * 2.4f * depth / (v.focal * 5.0f);   /* the mesh is about 5 units long */
    /* Round and round, with a slow nod and a little bank. */
    const Basis3 b = basis3_from_yaw_pitch_roll(time * FIGHTER_TURN, -0.1f + 0.08f * SDL_sinf(time * 0.7f), 0.25f * SDL_sinf(time * 0.45f));
    static const Vec3 LIGHT = { 0.5f, 0.8f, -0.3f };
    const Mesh3OrientedStyle style = {
        .base = { .palette = shapes_fighter_palette(SHIP_BALANCED), .line_width = 2.5f, .brightness = 1.0f, .light = &LIGHT, .ambient = 0.4f },
    };
    mesh3_draw_oriented(r, &v, shapes_fighter(SHIP_BALANCED), vec3(0.0f, 0.0f, 0.0f), scale, &b, &style);
}
