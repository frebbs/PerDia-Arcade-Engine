/* =============================================================================
 * states/settings.c: the settings screen (from the title or the pause menu)

 * Every change is applied straight away (app_apply_settings), so the
 * player sees and hears it; the file is written when leaving the screen.
 * The game's own settings (game/settings.def) have their rows after RENDER,
 * in the game's words.
 *
 * What it shows is a table of parts (ui/screen_layout.h; the default:
 * settings_layout_default, states/screen_tables.h): the backdrop, the
 * heading, the menu and the hint.
 * ============================================================================= */

#include "states/state.h"
#include "states/screen_draw.h"     /* what the screens share: the table's opening, the callbacks */
#include "states/screen_tables.h"   /* settings_layout_default */

#include "core/app.h"
#include "core/config.h"
#include "core/tuning.h"   /* tune.*: the tuned numbers */
#include "core/pacing.h"   /* the FRAME RATE choices */

/* The engine's rows, then the game's settings (GAME_SETTING_COUNT rows from
 * ITEM_GAME), then ACCESSIBILITY, CONTROLS and BACK. */
enum {
    ITEM_GRAPHICS, ITEM_BACKGROUND, ITEM_BLOOM, ITEM_CRT,
    ITEM_MASTER_VOLUME, ITEM_MUSIC_VOLUME, ITEM_FULLSCREEN, ITEM_RENDER,
    ITEM_FRAME_RATE, ITEM_VSYNC, ITEM_PERF,   /* engine 0.32: core/pacing.h, ui/perf_overlay.h */
    ITEM_GAME,
    ITEM_ACCESS = ITEM_GAME + GAME_SETTING_COUNT, ITEM_CONTROLS, ITEM_BACK, ITEM_COUNT
};

static bool is_game_row(int item)
{
    return item >= ITEM_GAME && item - ITEM_GAME < save_game_settings();
}

void settings_layout_default(ScreenLayout *l)
{
    screen_layout_clear(l);
    /* A full screen of its own (not an overlay): the bright neon of the
     * title or game would shine through any dimming. */
    screen_table_add(l, SCREEN_PART_BACKDROP, 0, 0.0f, 0.0f);
    screen_table_add(l, SCREEN_PART_HEADING, 0, tune.settings_heading_y, tune.settings_heading_size)->words.lit = false;
    /* 14 rows (M11 added RENDER; 0.32 FRAME RATE, VSYNC, PERFORMANCE), fewer
     * units each when the game adds rows: the tuned spacing, or tighter when
     * the rows would not fit above the hint line (from 250 the last row then
     * ends clear of the hint at 1010), and smaller words to suit. */
    const float room = tune.settings_hint_y - tune.settings_menu_y - tune.settings_hint_size * 2.0f;
    const float row = SDL_min(tune.settings_row_height, room / (float)ITEM_COUNT);
    ScreenPart *menu = screen_table_add(l, SCREEN_PART_MENU, 0, tune.settings_menu_y, SDL_min(tune.menu_text_size, row * 0.62f));
    menu->width = tune.settings_menu_width;
    menu->height = row;
    screen_table_add(l, SCREEN_PART_HINT, 0, tune.settings_hint_y, tune.settings_hint_size);
}

static void settings_enter(App *app)
{
    menu_init(&app->screens.settings.menu, ITEM_COUNT, 0);
    screen_open(SCREEN_SETTINGS, &app->screens.settings.layout, &app->screens.settings.menu);
}

/* Adds 'delta' to a stepped value and keeps it in 0..max. */
static void step(int *value, int delta, int max)
{
    *value = SDL_clamp(*value + delta, 0, max);
}

/* Changes the selected setting. 'delta' is -1 (left), +1 (right), or 0
 * (confirm: toggle a switch / go up one step, wrapping to 0 at the top). */
static void change(App *app, int item, int delta)
{
    Settings *s = &app->save.settings;
    if (is_game_row(item)) {   /* a game setting: left / right step (clamped), confirm goes round */
        const int g = item - ITEM_GAME;
        const int n = save_game_setting_count(g);
        s->game[g] = delta == 0 ? (s->game[g] + 1) % n : SDL_clamp(s->game[g] + delta, 0, n - 1);
        app_apply_settings(app);
        app_ui_sound(app, SFX_MENU_MOVE);
        return;
    }
    switch (item) {
    case ITEM_GRAPHICS:   s->sprites    = !s->sprites;    break;
    case ITEM_BACKGROUND: s->background = !s->background; break;
    case ITEM_BLOOM:      s->bloom      = !s->bloom;      break;
    case ITEM_CRT:        s->crt        = !s->crt;        break;
    case ITEM_FULLSCREEN: s->fullscreen = !s->fullscreen; break;
    case ITEM_RENDER:     s->render_native = !s->render_native; break;
    case ITEM_VSYNC:      s->vsync      = !s->vsync;      break;
    case ITEM_PERF:       s->show_perf  = !s->show_perf;  break;
    case ITEM_FRAME_RATE:   /* left / right step (clamped), confirm goes round */
        s->frame_cap = delta == 0 ? (s->frame_cap + 1) % PACE_CAP_COUNT : SDL_clamp(s->frame_cap + delta, 0, PACE_CAP_COUNT - 1);
        break;
    case ITEM_MASTER_VOLUME:
        if (delta == 0) s->master_volume = (s->master_volume + 1) % (SAVE_VOLUME_STEPS + 1);
        else            step(&s->master_volume, delta, SAVE_VOLUME_STEPS);
        break;
    case ITEM_MUSIC_VOLUME:
        if (delta == 0) s->music_volume = (s->music_volume + 1) % (SAVE_VOLUME_STEPS + 1);
        else            step(&s->music_volume, delta, SAVE_VOLUME_STEPS);
        break;
    default:
        return;
    }
    app_apply_settings(app);
    app_ui_sound(app, SFX_MENU_MOVE);   /* after the volume change, so it's heard at the new level */
}

static void leave(App *app)
{
    app_ui_sound(app, SFX_MENU_BACK);
    app_save(app);
    state_pop(app);
}

static void settings_update(App *app, float dt)
{
    Menu *m = &app->screens.settings.menu;
    screen_layout_place_menu(&app->screens.settings.layout, m);   /* the same place the layout draws the rows: the mouse can point at them */
    switch (menu_update(m, &app->input, dt)) {
    case MENU_EVENT_MOVED:
        app_ui_sound(app, SFX_MENU_MOVE);
        break;
    case MENU_EVENT_LEFT:
        change(app, m->selected, -1);
        break;
    case MENU_EVENT_RIGHT:
        change(app, m->selected, +1);
        break;
    case MENU_EVENT_CONFIRM:
        if (m->selected == ITEM_BACK) {
            leave(app);
            return;
        }
        if (m->selected == ITEM_ACCESS) {
            app_ui_sound(app, SFX_MENU_SELECT);
            state_push(app, STATE_ACCESS);
            return;
        }
        if (m->selected == ITEM_CONTROLS) {
            app_ui_sound(app, SFX_MENU_SELECT);
            state_push(app, STATE_CONTROLS);
            return;
        }
        change(app, m->selected, 0);
        break;
    case MENU_EVENT_BACK:
        leave(app);
        return;
    case MENU_EVENT_NONE:
        break;
    }
}

static const char *on_off(bool on)
{
    return on ? "ON" : "OFF";
}

static void settings_draw(App *app, float alpha)
{
    const Settings *s = &app->save.settings;
    MenuItemView items[ITEM_COUNT] = {
        [ITEM_GRAPHICS]      = { "GRAPHICS",      s->sprites ? "SPRITES" : "VECTOR", 0, 0 },
        [ITEM_BACKGROUND]    = { "BACKGROUND",    on_off(s->background), 0, 0 },
        [ITEM_BLOOM]         = { "GLOW",          on_off(s->bloom), 0, 0 },
        [ITEM_CRT]           = { "CRT EFFECT",    on_off(s->crt), 0, 0 },
        [ITEM_MASTER_VOLUME] = { "VOLUME",        NULL, s->master_volume, SAVE_VOLUME_STEPS },
        [ITEM_MUSIC_VOLUME]  = { "MUSIC",         NULL, s->music_volume, SAVE_VOLUME_STEPS },
        [ITEM_FULLSCREEN]    = { "FULLSCREEN",    on_off(s->fullscreen), 0, 0 },
        [ITEM_RENDER]        = { "RENDER",        s->render_native ? "NATIVE" : "1080P", 0, 0 },
        [ITEM_FRAME_RATE]    = { "FRAME RATE",    pacing_cap_word(s->frame_cap), 0, 0 },
        [ITEM_VSYNC]         = { "VSYNC",         on_off(s->vsync), 0, 0 },
        [ITEM_PERF]          = { "PERFORMANCE",   on_off(s->show_perf), 0, 0 },
        [ITEM_ACCESS]        = { "ACCESSIBILITY", NULL, 0, 0 },
        [ITEM_CONTROLS]      = { "CONTROLS",      NULL, 0, 0 },
        [ITEM_BACK]          = { "BACK",          NULL, 0, 0 },
    };
    /* The game's own settings: their words, or a bar. */
    static char words[SAVE_GAME_SETTINGS_MAX][32];   /* static: the views point at these */
    for (int item = ITEM_GAME; item < ITEM_ACCESS; item++) {   /* (no rows at all when the game lists none) */
        const int g = item - ITEM_GAME, id = g;
        if (save_game_setting_word(id, s->game[g], words[g], sizeof words[g])) {
            items[ITEM_GAME + g] = (MenuItemView){ save_game_setting_label(id), words[g], 0, 0 };
        } else {
            items[ITEM_GAME + g] = (MenuItemView){ save_game_setting_label(id), NULL, s->game[g], save_game_setting_count(id) - 1 };
        }
    }
    ScreenDraw draw = { .app = app, .alpha = alpha, .screen = SCREEN_SETTINGS };
    const ScreenContent content = {
        .heading = "SETTINGS",
        .hint    = "LEFT / RIGHT: CHANGE   ESC: BACK",
        .menu    = &app->screens.settings.menu,
        .items   = items,
        .light   = 1.0f,
        .time    = app->ui_time,
        .draw_backdrop = screen_draw_lights,
        .draw_game     = screen_draw_game_part,
        .user    = &draw,   /* the address of a local: valid until this function returns, which is after the draw */
    };
    screen_layout_draw(&app->renderer, &app->screens.settings.layout, &content);
}

const StateDef STATE_DEF_SETTINGS = {
    .name    = "settings",
    .overlay = false,
    .enter   = settings_enter,
    .update  = settings_update,
    .draw    = settings_draw,
};
