/* =============================================================================
 * ui/theme.c: the theme in use, made once from the defaults and the game's hook
 * ============================================================================= */

#include "ui/theme.h"
#include "game/game_info.h"   /* GAME_UI_THEME, if the game has one */

#include <stdbool.h>

/* The one theme in use, and whether it has been made yet. 'static' at file
 * scope: one copy for the whole program, private to this file. */
static UiTheme theme_in_use;
static bool    theme_made;

void ui_theme_defaults(UiTheme *theme)
{
    *theme = (UiTheme){
        .heading  = { 1.0f, 0.25f, 0.8f, 1.0f },
        .subtitle = { 0.3f, 0.85f, 1.0f, 0.8f },
        .hint     = { 0.3f, 0.6f, 0.8f, 0.7f },
        .item     = { 0.35f, 0.75f, 0.9f, 1.0f },
        .selected = { 1.0f, 0.3f, 0.85f, 1.0f },
        .value    = { 0.3f, 0.9f, 1.0f, 1.0f },
        .bar_off  = { 0.12f, 0.18f, 0.25f, 1.0f },
        .text     = { 0.75f, 0.92f, 1.0f, 1.0f },
        .row      = { 0.55f, 0.9f, 1.0f, 0.9f },
        .empty    = { 0.3f, 0.5f, 0.7f, 0.35f },
        .best     = { 1.0f, 0.82f, 0.3f, 1.0f },
        .warning  = { 1.0f, 0.55f, 0.1f, 1.0f },
        .done     = { 0.3f, 1.0f, 0.6f, 1.0f },
        .locked   = { 0.16f, 0.2f, 0.28f, 1.0f },
        .letter   = { 0.3f, 0.95f, 1.0f, 1.0f },
        .slot     = { 1.0f, 0.85f, 0.3f, 1.0f },
        .panel    = { 0.02f, 0.01f, 0.06f, 0.95f },
        .face         = MENU_FACE_DISPLAY,
        .heading_face = MENU_FACE_DISPLAY,
        .layer        = RENDER_LAYER_SCENE,
    };
}

const UiTheme *ui_theme(void)
{
    if (!theme_made) {
        ui_theme_defaults(&theme_in_use);
#ifdef GAME_UI_THEME
        GAME_UI_THEME(&theme_in_use);   /* the game's own colours for the roles it wants */
#endif
        theme_made = true;
    }
    return &theme_in_use;
}

void ui_theme_set(const UiTheme *theme)
{
    if (theme == NULL) {
        theme_made = false;   /* made again on the next ui_theme() */
        return;
    }
    theme_in_use = *theme;
    theme_made   = true;
}
