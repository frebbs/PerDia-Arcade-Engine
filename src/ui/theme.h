/* =============================================================================
 * ui/theme.h: the colours of the screens round a game, by role, and the
 * face and layer their words are drawn in
 *
 * The title, the menus, the settings, controls, achievements, high-score,
 * name-entry, launch, pause and how-to-play screens, the DEMO label and the
 * achievement toast draw their words and frames in a few colours, each with
 * a ROLE: a heading, the selected menu item, a hint... This header names the
 * roles, and every one of those screens asks ui_theme() for its colours, so
 * a game changes the look of all of them in one place (engine 0.28).
 *
 * THE WORDS' FACE AND LAYER (engine 0.56): every word those screens draw
 * takes the theme's 'face' (headings and the title's logo: 'heading_face')
 * and its 'layer': the parts of a screen's table (ui/screen_layout.h's
 * screen_part fills them from here), what a screen draws itself (the score
 * tables, the controls' keys, the help rows, the achievement list, the name
 * entry's letters, the launch screen's craft: screen_text), the DEMO label
 * and the toast. So a theme with the real font on the interface layer
 * turns every screen from neon strokes into crisp, solid words, without a
 * GAME_SCREEN_LAYOUT. The faces are ui/menu.h's five (the vector font's
 * display, reading and round faces, the real font regular and semibold).
 *
 * The defaults are the engine's neon magenta and cyan, in the vector
 * font's display face, in the scene (bloomed): the arcade look. A game that wants its
 * own names a function in game/game_info.h:
 *     #define GAME_UI_THEME my_ui_theme
 *     struct UiTheme;
 *     void my_ui_theme(struct UiTheme *theme);
 * The engine fills a UiTheme with the defaults, then hands it to that
 * function once, the first time a screen asks: the game changes the roles it
 * wants and leaves the rest. It must not keep the pointer.
 *
 * OWNERSHIP: the theme in use is one 'static' UiTheme inside ui/theme.c,
 * alive for the whole run. ui_theme() returns a pointer to it as 'const':
 * readers may look, not change. Colours are passed by value elsewhere (a
 * Color is 16 bytes), so a screen copies what it needs.
 *
 * Example (the engine's screens, e.g. src/states/title.c and ui/menu.c,
 * read a role each time they draw; a game's hook changes a few):
 *     #define HINT_COLOR (ui_theme()->hint)
 *     font_draw_text(r, "ESC: BACK", vec2(cx, tune.title_hint_y), tune.title_hint_size,
 *                    FONT_ALIGN_CENTER, HINT_COLOR);
 *     void my_ui_theme(struct UiTheme *theme)
 *     {
 *         theme->heading = (Color){ 1.0f, 0.6f, 0.1f, 1.0f };
 *         theme->face = MENU_FACE_REAL;              // the real font ...
 *         theme->heading_face = MENU_FACE_REAL_BOLD;
 *         theme->layer = RENDER_LAYER_UI;           // ... drawn after the bloom: no glow
 *     }
 * ============================================================================= */
#pragma once

#include "render/layer.h"      /* RenderLayer */
#include "render/renderer.h"   /* Color */
#include "ui/menu.h"           /* MenuFace: the five faces */

/* The colours of the screens, one field per role. Plain values: a theme is
 * copied whole by assignment (ui_theme_set does exactly that). */
typedef struct UiTheme {
    Color heading;    /* headings, the title's logo and its line, DEMO, the toast's frame */
    Color subtitle;   /* the line under a heading, high scores on the title, a frame round the pause menu, the toast's header */
    Color hint;       /* key hints, notes, column heads, a locked craft */
    Color item;       /* a menu item; the accessibility screen's explanation; an achievement's description */
    Color selected;   /* the selected menu item and its chevrons; an earned achievement's name; the toast's name */
    Color value;      /* a menu item's value and lit bar; the controls screen's keys */
    Color bar_off;    /* the unlit steps of a bar */
    Color text;       /* HOW TO PLAY's body text */
    Color row;        /* a high-score table's rows */
    Color empty;      /* an empty row of a table */
    Color best;       /* the top score; OK on name entry */
    Color warning;    /* waiting for a key on the controls screen; a cheated run */
    Color done;       /* UNLOCKED on the achievements screen */
    Color locked;     /* an achievement not yet earned (kept dim: neon text blooms) */
    Color letter;     /* the letters of name entry, the score being entered */
    Color slot;       /* the selected key slot on the controls screen */
    Color panel;      /* the toast's background */
    MenuFace    face;           /* the words of every screen, the DEMO label and the toast */
    MenuFace    heading_face;   /* a screen's heading and the title's logo */
    RenderLayer layer;          /* where they are drawn: the scene (bloomed) or an interface layer (crisp) */
} UiTheme;

/* Fills '*theme' (out: every field written) with the engine's own colours
 * (the look of every game before 0.28): the display face, in the scene. */
void ui_theme_defaults(UiTheme *theme);

/* The theme in use: the defaults changed by the game's GAME_UI_THEME, if it
 * has one (asked on the first call). Never NULL; it points at the engine's
 * own static copy, alive for the whole run: read it, do not free it. */
const UiTheme *ui_theme(void);

/* Replaces the theme in use with a copy of *theme (a test, or a game that
 * changes its look while running); 'theme' is only read, so it may be a
 * local. NULL puts back the defaults and the game's hook (made again on the
 * next ui_theme()). */
void ui_theme_set(const UiTheme *theme);
