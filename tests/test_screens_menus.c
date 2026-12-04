/* =============================================================================
 * tests/test_screens_menus.c: the screens that are a menu (pause, settings,
 * accessibility, controls, launch) as tables of parts: THE DEFAULT IS
 * UNCHANGED
 *
 * Headless, for the game this test is built with. The method is
 * tests/screen_test.h's: each screen's drawing as it was written up to
 * engine 0.53, before the screen was a table (ui/screen_layout.h), is
 * copied below as the REFERENCE (its file-level names given a prefix:
 * PA_, SE_, AC_, CO_, LA_), and the state's draw must give the same
 * vertices bit for bit, in a handful of cases each (selections, values,
 * the controls' two pages and their "press a key" state, an open and a
 * locked craft), and the numbers recorded from the old code for the sample
 * game and the starter (and PerDia Orbit's launch screen, whose craft and
 * lines are its own). Kept as they were written: do not bring the
 * references up to date with the engine.
 * ============================================================================= */

#include "screen_test.h"

#include <stdio.h>
#include "core/pacing.h"
#include "core/tuning.h"
#include "core/words.h"
#include "render/font.h"
#include "render/neon.h"
#include "states/launch_lines.h"
#include "states/screen_tables.h"
#include "ui/theme.h"

enum { CASES = 8 };   /* cases a screen (some use fewer) */
static const Uint64 TICKS[CASES] = { 0, 37, 200, 512, 900, 3000, 4321, 70000 };

/* ---- Pause: the reference ------------------------------------------------------- */

enum { PA_ITEM_RESUME, PA_ITEM_SETTINGS, PA_ITEM_QUIT, PA_ITEM_COUNT };

#define PA_HEADING (ui_theme()->heading)

#define PA_FRAME   (ui_theme()->subtitle)

static void PA_pause_draw(App *app, float alpha)
{
    (void)alpha;
    Renderer *r = &app->renderer;
    const float cx = (float)GAME_WIDTH * 0.5f;

    /* Darken the frozen game a little, then put the menu on a dark panel
     * with a neon frame, so it reads clearly over the bright field. */
    const Color dim = { 0.0f, 0.0f, 0.0f, 0.5f };
    renderer_rect(r, vec2(cx, (float)GAME_HEIGHT * 0.5f), (float)GAME_WIDTH, (float)GAME_HEIGHT, dim);

    const float top = tune.pause_panel_top, bottom = tune.pause_panel_bottom, half_w = tune.pause_panel_half_width;
    neon_panel(r, vec2(cx, (top + bottom) * 0.5f), vec2(half_w * 2.0f, bottom - top), PA_FRAME, tune.pause_panel_fill_alpha);   /* M12: the shared panel */

    font_draw_text(r, "PAUSED", vec2(cx, tune.pause_heading_y), tune.pause_heading_size, FONT_ALIGN_CENTER, PA_HEADING);
    const MenuItemView items[PA_ITEM_COUNT] = {
        [PA_ITEM_RESUME]   = { .label = "RESUME" },
        [PA_ITEM_SETTINGS] = { .label = "SETTINGS" },
        [PA_ITEM_QUIT]     = { .label = "QUIT TO TITLE" },
    };
    menu_draw(&app->screens.pause.menu, r, items, tune.pause_menu_y, 0.0f, app->ui_time);
}

/* ---- Settings: the reference ---------------------------------------------------- */

/* The engine's rows, then the game's settings (GAME_SETTING_COUNT rows from
 * SE_ITEM_GAME), then ACCESSIBILITY, CONTROLS and BACK. */
enum {
    SE_ITEM_GRAPHICS, SE_ITEM_BACKGROUND, SE_ITEM_BLOOM, SE_ITEM_CRT,
    SE_ITEM_MASTER_VOLUME, SE_ITEM_MUSIC_VOLUME, SE_ITEM_FULLSCREEN, SE_ITEM_RENDER,
    SE_ITEM_FRAME_RATE, SE_ITEM_VSYNC, SE_ITEM_PERF,   /* engine 0.32: core/pacing.h, ui/perf_overlay.h */
    SE_ITEM_GAME,
    SE_ITEM_ACCESS = SE_ITEM_GAME + GAME_SETTING_COUNT, SE_ITEM_CONTROLS, SE_ITEM_BACK, SE_ITEM_COUNT
};

#define SE_HEADING    (ui_theme()->heading)

#define SE_HINT_COLOR (ui_theme()->hint)

static const char *SE_on_off(bool on)
{
    return on ? "ON" : "OFF";
}

static void SE_settings_draw(App *app, float alpha)
{
    (void)alpha;
    Renderer *r = &app->renderer;
    const Settings *s = &app->save.settings;
    const float cx = (float)GAME_WIDTH * 0.5f;

    /* A full screen of its own (not an overlay): the bright neon of the
     * title or game would shine through any dimming. */
    backdrop_draw(r, &app->art, app->ui_ticks, alpha, 1.0f, NULL);

    font_draw_text(r, "SETTINGS", vec2(cx, tune.settings_heading_y), tune.settings_heading_size, FONT_ALIGN_CENTER, SE_HEADING);
    MenuItemView items[SE_ITEM_COUNT] = {
        [SE_ITEM_GRAPHICS]      = { "GRAPHICS",      s->sprites ? "SPRITES" : "VECTOR", 0, 0 },
        [SE_ITEM_BACKGROUND]    = { "BACKGROUND",    SE_on_off(s->background), 0, 0 },
        [SE_ITEM_BLOOM]         = { "GLOW",          SE_on_off(s->bloom), 0, 0 },
        [SE_ITEM_CRT]           = { "CRT EFFECT",    SE_on_off(s->crt), 0, 0 },
        [SE_ITEM_MASTER_VOLUME] = { "VOLUME",        NULL, s->master_volume, SAVE_VOLUME_STEPS },
        [SE_ITEM_MUSIC_VOLUME]  = { "MUSIC",         NULL, s->music_volume, SAVE_VOLUME_STEPS },
        [SE_ITEM_FULLSCREEN]    = { "FULLSCREEN",    SE_on_off(s->fullscreen), 0, 0 },
        [SE_ITEM_RENDER]        = { "RENDER",        s->render_native ? "NATIVE" : "1080P", 0, 0 },
        [SE_ITEM_FRAME_RATE]    = { "FRAME RATE",    pacing_cap_word(s->frame_cap), 0, 0 },
        [SE_ITEM_VSYNC]         = { "VSYNC",         SE_on_off(s->vsync), 0, 0 },
        [SE_ITEM_PERF]          = { "PERFORMANCE",   SE_on_off(s->show_perf), 0, 0 },
        [SE_ITEM_ACCESS]        = { "ACCESSIBILITY", NULL, 0, 0 },
        [SE_ITEM_CONTROLS]      = { "CONTROLS",      NULL, 0, 0 },
        [SE_ITEM_BACK]          = { "BACK",          NULL, 0, 0 },
    };
    /* The game's own settings: their words, or a bar. */
    static char words[SAVE_GAME_SETTINGS_MAX][32];   /* static: the views point at these */
    for (int item = SE_ITEM_GAME; item < SE_ITEM_ACCESS; item++) {   /* (no rows at all when the game lists none) */
        const int g = item - SE_ITEM_GAME, id = g;
        if (save_game_setting_word(id, s->game[g], words[g], sizeof words[g])) {
            items[SE_ITEM_GAME + g] = (MenuItemView){ save_game_setting_label(id), words[g], 0, 0 };
        } else {
            items[SE_ITEM_GAME + g] = (MenuItemView){ save_game_setting_label(id), NULL, s->game[g], save_game_setting_count(id) - 1 };
        }
    }
    /* 14 rows (M11 added RENDER; 0.32 FRAME RATE, VSYNC, PERFORMANCE), fewer
     * units each when the game adds rows: from 250 the last row ends clear
     * of the hint line at 1010 (settings_enter). */
    menu_draw(&app->screens.settings.menu, r, items, tune.settings_menu_y, tune.settings_menu_width, app->ui_time);

    font_draw_text(r, "LEFT / RIGHT: CHANGE   ESC: BACK", vec2(cx, tune.settings_hint_y), tune.settings_hint_size,
                   FONT_ALIGN_CENTER, SE_HINT_COLOR);
}

/* ---- Accessibility: the reference ----------------------------------------------- */

enum { AC_ITEM_FLASHING, AC_ITEM_COLOUR, AC_ITEM_SPEED, AC_ITEM_AUTOFIRE, AC_ITEM_HUD, AC_ITEM_SHAKE, AC_ITEM_BACK, AC_ITEM_COUNT };

#define AC_HEADING    (ui_theme()->heading)

#define AC_HINT_COLOR (ui_theme()->hint)

#define AC_INFO_COLOR (ui_theme()->item)

/* What each option does, shown under the menu for the selected row: the
 * game's words since the notes became the game's (core/words.h; their
 * defaults are the words this screen had). */
static const char *const AC_INFO[AC_ITEM_COUNT] = {
    [AC_ITEM_FLASHING] = GAME_ACCESS_NOTE_FLASHING,
    [AC_ITEM_COLOUR]   = GAME_ACCESS_NOTE_COLOUR_AID,
    [AC_ITEM_SPEED]    = GAME_ACCESS_NOTE_SPEED,
    [AC_ITEM_AUTOFIRE] = GAME_ACCESS_NOTE_AUTOFIRE,
    [AC_ITEM_HUD]      = GAME_ACCESS_NOTE_HUD_SIZE,
    [AC_ITEM_SHAKE]    = GAME_ACCESS_NOTE_SHAKE,
    [AC_ITEM_BACK]     = "",
};

/* The rows a game shows (its GAME_ACCESS_NO_* switches take some out), in
 * order: worked out here on its own, not with the screen's access_rows. */
static int AC_rows(int rows[AC_ITEM_COUNT])
{
    int n = 0;
    for (int item = 0; item < AC_ITEM_COUNT; item++) {
#ifdef GAME_ACCESS_NO_AUTOFIRE
        if (item == AC_ITEM_AUTOFIRE) continue;
#endif
#ifdef GAME_ACCESS_NO_COLOUR_AID
        if (item == AC_ITEM_COLOUR) continue;
#endif
#ifdef GAME_ACCESS_NO_HUD_SIZE
        if (item == AC_ITEM_HUD) continue;
#endif
        rows[n++] = item;
    }
    return n;
}

static const char *AC_on_off(bool on)
{
    return on ? "ON" : "OFF";
}

static void AC_access_draw(App *app, float alpha)
{
    (void)alpha;
    Renderer *r = &app->renderer;
    const Settings *s = &app->save.settings;
    const float cx = (float)GAME_WIDTH * 0.5f;

    backdrop_draw(r, &app->art, app->ui_ticks, alpha, 1.0f, NULL);
    font_draw_text(r, "ACCESSIBILITY", vec2(cx, tune.access_heading_y), tune.access_heading_size, FONT_ALIGN_CENTER, AC_HEADING);

    char speed[16];
    snprintf(speed, sizeof speed, "< %d%% >", save_speed_percent(s->game_speed));
    const MenuItemView every[AC_ITEM_COUNT] = {
        [AC_ITEM_FLASHING] = { "REDUCE FLASHING", AC_on_off(s->reduce_flashing), 0, 0 },
        [AC_ITEM_COLOUR]   = { "COLOUR AID",      AC_on_off(s->colour_aid), 0, 0 },
        [AC_ITEM_SPEED]    = { "GAME SPEED",      speed, 0, 0 },
        [AC_ITEM_AUTOFIRE] = { "AUTO-FIRE",       AC_on_off(s->autofire), 0, 0 },
        [AC_ITEM_HUD]      = { "HUD SIZE",        s->hud_large ? "LARGE" : "NORMAL", 0, 0 },
        [AC_ITEM_SHAKE]    = { "SCREEN SHAKE",    NULL, s->shake, SAVE_SHAKE_STEPS },
        [AC_ITEM_BACK]     = { "BACK",            NULL, 0, 0 },
    };
    int rows[AC_ITEM_COUNT];
    const int count = AC_rows(rows);
    MenuItemView items[AC_ITEM_COUNT];
    for (int i = 0; i < count; i++) items[i] = every[rows[i]];
    menu_draw(&app->screens.access.menu, r, items, tune.access_menu_y, tune.access_menu_width, app->ui_time);

    font_draw_text(r, AC_INFO[rows[app->screens.access.menu.selected]], vec2(cx, tune.access_info_y), tune.access_info_size, FONT_ALIGN_CENTER, AC_INFO_COLOR);
    font_draw_text(r, "LEFT / RIGHT: CHANGE   ESC: BACK", vec2(cx, tune.access_hint_y), tune.access_hint_size,
                   FONT_ALIGN_CENTER, AC_HINT_COLOR);
}

/* ---- Controls: the reference ---------------------------------------------------- */

/* The CO_rows: the game's rebindable actions in its list's order, then PAUSE,
 * then two buttons. Worked out from the list once (CO_rows_count == 0 until then). */
static Action CO_rows[ACTION_COUNT];

static int CO_rows_count;

static void CO_build_rows(void)
{
    CO_rows_count = 0;
    for (int a = 0; a < ACTION_GAME_COUNT; a++) {
        if (input_action_rebindable((Action)a) && !(input_action_flags((Action)a) & INPUT_ACTION_HIDDEN)) CO_rows[CO_rows_count++] = (Action)a;
    }
    CO_rows[CO_rows_count++] = ACTION_MENU;
}

/* Row 0 picks the device (keyboard and mouse, or gamepad); the action CO_rows follow. */
enum { CO_ITEM_DEVICE = 0, CO_FIRST_ACTION = 1 };

static int CO_item_reset(void) { return CO_FIRST_ACTION + CO_rows_count; }

static int CO_item_back(void)  { return CO_item_reset() + 1; }

/* The slots of a row: two keys and a mouse button on the keyboard page
 * (PAUSE takes no mouse button), two pad buttons on the gamepad page. */
enum { CO_MOUSE_SLOT = INPUT_KEYS_PER_ACTION };

static int CO_slot_count(const App *app, Action action)
{
    return (app->screens.controls.pad || action == ACTION_MENU) ? INPUT_KEYS_PER_ACTION : INPUT_KEYS_PER_ACTION + 1;
}

static bool CO_is_action_row(int item)
{
    return item >= CO_FIRST_ACTION && item < CO_item_reset();
}

#define CO_HEADING    (ui_theme()->heading)

#define CO_HINT_COLOR (ui_theme()->hint)

#define CO_LISTEN     (ui_theme()->warning)

#define CO_SELECTED   (ui_theme()->selected)   /* the selected row's words (as the menus' selected item) */

#define CO_VALUE      (ui_theme()->slot)   /* the selected slot */

#define CO_ITEM       (ui_theme()->value)

/* "Space" or "-" for an empty slot. SDL knows each key's name (CO_slot_text
 * writes it in capitals). */
static const char *CO_key_name(SDL_Scancode key)
{
    if (key == SDL_SCANCODE_UNKNOWN) return "-";
    const char *name = SDL_GetScancodeName(key);
    return (name != NULL && name[0] != '\0') ? name : "?";
}

/* One slot's text: the binding, in < > when it is the selected slot of
 * the selected row, or what to press while listening for it. */
static void CO_slot_text(const App *app, int row, int b, char *out, size_t size)
{
    const Action act = CO_rows[row];
    const bool pad = app->screens.controls.pad;
    const char *name = b == CO_MOUSE_SLOT ? input_mouse_name(input_mouse_binding(&app->input, act))
                     : pad ? input_button_name(app->input.pads[act][b]) : CO_key_name(app->input.keys[act][b]);
    const bool here = CO_FIRST_ACTION + row == app->screens.controls.menu.selected && b == app->screens.controls.slot;
    if (here && app->screens.controls.listening) snprintf(out, size, "%s", pad ? "< PRESS >" : b == CO_MOUSE_SLOT ? "< CLICK >" : "< PRESS >");
    else if (here)                               snprintf(out, size, "< %s >", name);
    else                                         snprintf(out, size, "%s", name);
    /* SDL's key names are mixed case ("Left Shift"); the screen shows them
     * in capitals, as every word of the engine's screens. */
    for (char *p = out; *p != '\0'; p++) *p = (char)SDL_toupper((unsigned char)*p);
}

static void CO_controls_draw(App *app, float alpha)
{
    (void)alpha;
    Renderer *r = &app->renderer;
    const float cx = (float)GAME_WIDTH * 0.5f;
    backdrop_draw(r, &app->art, app->ui_ticks, alpha, 1.0f, NULL);
    font_draw_text(r, "CONTROLS", vec2(cx, tune.controls_heading_y), tune.controls_heading_size, FONT_ALIGN_CENTER, CO_HEADING);

    /* A table: the game's words for each action on the left, then one
     * column per slot, each under its heading. The menu (menu_draw) draws
     * the CO_rows without values: it keeps the selection's chevrons and the
     * CO_rows' places, where the mouse points. */
    const Menu *m = &app->screens.controls.menu;
    const bool pad = app->screens.controls.pad;
    const float row = m->row_height, top = tune.controls_menu_y, width = tune.controls_menu_width;
    /* The table is wider than the menu's own CO_rows: the words, then three columns. */
    const float table = SDL_min((float)GAME_WIDTH - 160.0f, width * 1.45f), left = cx - table * 0.5f;
    const float size = SDL_min(tune.menu_text_size, row * 0.6f), head = SDL_max(size * 0.55f, 13.0f);
    const float col[3] = { left + table * 0.42f, left + table * 0.63f, left + table * 0.84f };
    const char *heads[3] = { pad ? "BUTTON 1" : "KEY 1", pad ? "BUTTON 2" : "KEY 2", "MOUSE" };
    const int columns = pad ? 2 : 3;
    for (int c = 0; c < columns; c++) {
        font_draw_text(r, heads[c], vec2(col[c], menu_row_y(m, top, CO_FIRST_ACTION) - head - row * 0.25f), head, FONT_ALIGN_CENTER, CO_HINT_COLOR);
    }
    static MenuItemView items[ACTION_COUNT + 4];   /* static: big enough for every action, kept off the stack */
    items[CO_ITEM_DEVICE] = (MenuItemView){ .label = "DEVICE", .value = pad ? "< GAMEPAD >" : "< KEYBOARD AND MOUSE >" };
    for (int i = 0; i < CO_rows_count; i++) items[CO_FIRST_ACTION + i] = (MenuItemView){ .label = "" };
    items[CO_item_reset()] = (MenuItemView){ .label = "RESET DEFAULTS" };
    items[CO_item_back()]  = (MenuItemView){ .label = "BACK" };
    /* On an action row the chevrons go round the whole table, not the menu's narrower width. */
    Menu shown = *m;
    if (CO_is_action_row(m->selected)) shown.selected = -1;
    menu_draw(&shown, r, items, top, width, app->ui_time);
    if (CO_is_action_row(m->selected)) {
        const float ym = menu_row_y(m, top, m->selected) + size * 0.5f, k = head;
        const float lx = left - 24.0f, rx = left + table + 24.0f;
        neon_line(r, vec2(lx - k, ym - k), vec2(lx, ym), tune.menu_chevron_width, CO_SELECTED);
        neon_line(r, vec2(lx - k, ym + k), vec2(lx, ym), tune.menu_chevron_width, CO_SELECTED);
        neon_line(r, vec2(rx + k, ym - k), vec2(rx, ym), tune.menu_chevron_width, CO_SELECTED);
        neon_line(r, vec2(rx + k, ym + k), vec2(rx, ym), tune.menu_chevron_width, CO_SELECTED);
    }
    for (int i = 0; i < CO_rows_count; i++) {
        const bool sel = CO_FIRST_ACTION + i == m->selected;
        const float y = menu_row_y(m, top, CO_FIRST_ACTION + i);
        font_draw_text(r, input_action_label(CO_rows[i]), vec2(left, y), size, FONT_ALIGN_LEFT, sel ? CO_SELECTED : CO_ITEM);
        for (int b = 0; b < CO_slot_count(app, CO_rows[i]); b++) {
            char text[48];
            CO_slot_text(app, i, b, text, sizeof text);
            const bool here = sel && b == app->screens.controls.slot;
            font_draw_text(r, text, vec2(col[b], y), size, FONT_ALIGN_CENTER, here ? (app->screens.controls.listening ? CO_LISTEN : CO_VALUE) : CO_ITEM);
        }
    }

    const char *hint;
    if (app->screens.controls.listening && pad) hint = "PRESS THE NEW BUTTON   B: CANCEL   BACK: EMPTY";
    else if (app->screens.controls.listening && app->screens.controls.slot == CO_MOUSE_SLOT) hint = "CLICK  SCROLL OR PINCH   ESC: CANCEL   BACKSPACE: EMPTY";
    else if (app->screens.controls.listening) hint = "PRESS THE NEW KEY   ESC: CANCEL   BACKSPACE: EMPTY";
    else hint = "UP / DOWN: ACTION   LEFT / RIGHT: SLOT   ENTER: CHANGE   ESC: BACK";
    font_draw_text(r, hint, vec2(cx, tune.controls_hint_y), tune.controls_hint_size, FONT_ALIGN_CENTER, app->screens.controls.listening ? CO_LISTEN : CO_HINT_COLOR);
    font_draw_text(r, pad ? "B START AND GUIDE ALWAYS WORK THE MENUS   THE STICK ALWAYS MOVES"
                          : "MENU KEYS ARROWS ENTER ESC ALWAYS WORK",
                   vec2(cx, tune.controls_note_y), tune.controls_note_size, FONT_ALIGN_CENTER, CO_HINT_COLOR);
}

/* ---- Launch: the reference ------------------------------------------------------ */

enum { LA_ITEM_MODE, LA_ITEM_DIFFICULTY, LA_ITEM_SHIP, LA_ITEM_START, LA_ITEM_COUNT };

#define LA_HEAD_COLOR (ui_theme()->heading)

#define LA_SUB_COLOR  (ui_theme()->subtitle)

#define LA_HINT_COLOR (ui_theme()->hint)

/* The size at which 'text', centred on 'x', stays on the screen: 'size',
 * or smaller for a line too long for the room between 'x' and the nearer
 * edge (less a margin). The craft's panel sits off the middle, so a long
 * line of numbers would otherwise run off the right edge. */
static float LA_fit_size(const char *text, float x, float size)
{
    enum { EDGE = 24 };   /* game units kept clear at the screen's edge */
    const float room = 2.0f * (SDL_min(x, (float)GAME_WIDTH - x) - (float)EDGE);
    const float width = font_text_width(text, size);
    return (width > room && room > 0.0f) ? size * room / width : size;
}

/* The chosen craft on the right: its picture, a line about it and its
 * numbers; or, still locked, a dim outline and how to earn it. */
static void LA_draw_ship_preview(App *app, ShipType ship)
{
    Renderer *r = &app->renderer;
    const ShipDef *def = ship_def(ship);
    const bool open = app_ship_unlocked(app, ship);
    const float x = tune.launch_ship_x, y = tune.launch_ship_y, size = tune.launch_ship_text_size, line = size * 1.9f;
    float below = y + tune.launch_ship_size * 0.75f;
    /* A locked craft is drawn dim and without art (NULL: its vector outline). */
    ship_draw(r, open ? &app->art : NULL, ship, vec2(x, y), tune.launch_ship_size, 0.0f, open ? 1.0f : tune.launch_locked_alpha);
    font_draw_text(r, def->name, vec2(x, below), LA_fit_size(def->name, x, size * 1.8f), FONT_ALIGN_CENTER, open ? def->color : LA_HINT_COLOR);
    below += size * 1.8f + line * 0.6f;
    if (!open) {
        font_draw_text(r, "LOCKED", vec2(x, below), size * 1.3f, FONT_ALIGN_CENTER, LA_HINT_COLOR);
        font_draw_text(r, def->unlock_text, vec2(x, below + line * 1.2f), LA_fit_size(def->unlock_text, x, size), FONT_ALIGN_CENTER, LA_SUB_COLOR);
        return;
    }
    font_draw_text(r, def->about, vec2(x, below), LA_fit_size(def->about, x, size), FONT_ALIGN_CENTER, LA_SUB_COLOR);
    /* Its lines of numbers: the game's own (GAME_LAUNCH_LINES) or the
     * engine's one line of shot stats (states/launch_lines.h); none at all is
     * fine. A local array: it lives until this function returns. */
    char lines[LAUNCH_LINES_MAX][LAUNCH_LINE_LEN];
    const int count = launch_lines_for((int)ship, lines, LAUNCH_LINES_MAX);
    for (int i = 0; i < count; i++) {
        font_draw_text(r, lines[i], vec2(x, below + line * (float)(i + 1)), LA_fit_size(lines[i], x, size), FONT_ALIGN_CENTER, LA_HINT_COLOR);
    }
}

static void LA_launch_draw(App *app, float alpha)
{
    Renderer *r = &app->renderer;
    const float cx = (float)GAME_WIDTH * 0.5f;
    backdrop_draw_title(r, &app->art, app->ui_ticks, alpha);   /* the title loop under the lights */
    backdrop_draw(r, &app->art, app->ui_ticks, alpha, 1.0f, NULL);

    font_draw_text(r, "LAUNCH", vec2(cx, tune.launch_heading_y), tune.launch_heading_size, FONT_ALIGN_CENTER, color_scale(LA_HEAD_COLOR, tune.launch_heading_brightness));
    float w = font_text_width("LAUNCH", tune.launch_heading_size) * 0.5f;
    neon_line(r, vec2(cx - w, tune.launch_heading_line_y), vec2(cx + w, tune.launch_heading_line_y), tune.launch_heading_line_width, LA_HEAD_COLOR);

    const Difficulty d = (Difficulty)app->save.settings.difficulty;
    const GameMode mode = (GameMode)app->save.settings.mode;
    const ShipType ship = (ShipType)app->save.settings.ship;
    char mode_text[32], diff_text[32], ship_text[40];
    snprintf(ship_text, sizeof ship_text, "< %s >", ship_def(ship)->name);
    snprintf(mode_text, sizeof mode_text, "< %s >", game_mode_name(mode));
    snprintf(diff_text, sizeof diff_text, "< %s >", difficulty_profile(d)->name);

    const MenuItemView items[LA_ITEM_COUNT] = {
        [LA_ITEM_MODE]       = { .label = "MODE", .value = mode_text },
        [LA_ITEM_DIFFICULTY] = { .label = "DIFFICULTY", .value = diff_text },
        [LA_ITEM_SHIP]       = { .label = GAME_WORD_CRAFT, .value = ship_text },
        [LA_ITEM_START]      = { .label = "START" },
    };
    menu_draw(&app->screens.launch.menu, r, items, tune.launch_menu_y, tune.launch_menu_width, app->ui_time);
    LA_draw_ship_preview(app, ship);
    if (app->dev_unlock_all) {
        font_draw_text(r, "DEV: EVERY " GAME_WORD_CRAFT " UNLOCKED", vec2(cx, tune.launch_hint_y + tune.launch_hint_size * 1.6f), tune.launch_hint_size * 0.8f,
                       FONT_ALIGN_CENTER, ui_theme()->warning);
    }


    /* The best of this mode and difficulty (Daily: today's), and whose. */
    const ScoreTable *t = scores_table(&app->scores, mode, d);
    char hi_text[80];
    snprintf(hi_text, sizeof hi_text, "%s  %s %07d", mode == MODE_DAILY ? "BEST TODAY" : "HI SCORE",
             t->count > 0 ? t->entries[0].initials : "...", t->count > 0 ? t->entries[0].score : 0);
    font_draw_text(r, hi_text, vec2(cx, tune.launch_hiscore_y), tune.launch_hiscore_size, FONT_ALIGN_CENTER, LA_SUB_COLOR);
    char about_text[96];
    snprintf(about_text, sizeof about_text, "%s", game_mode_about(mode));   /* the game's own line about the mode */
    if (mode == MODE_DAILY) {   /* which day's run it is (UTC, so the same day for everyone, unless the game keeps local days) */
        const int date = app_today();
        snprintf(about_text, sizeof about_text, "%s   %04d-%02d-%02d%s", game_mode_about(MODE_DAILY), date / 10000, (date / 100) % 100, date % 100,
                 game_mode_daily_local() ? "" : " UTC");
    }
    font_draw_text(r, about_text, vec2(cx, tune.launch_mode_about_y), tune.launch_mode_about_size, FONT_ALIGN_CENTER, LA_HINT_COLOR);

    font_draw_text(r, "UP / DOWN: CHOOSE   LEFT / RIGHT: CHANGE   ENTER: START   ESC: BACK", vec2(cx, tune.launch_hint_y), tune.launch_hint_size,
                   FONT_ALIGN_CENTER, LA_HINT_COLOR);
}

/* ---- RECORDED from the old code (tests/screen_test.h says how) ------------------- */

static const StRecorded PAUSE_SAMPLE[] = {
    { 786, 1, 0x752cbed68cab1d34ull }, { 786, 1, 0x1b586a89d76315a5ull }, { 786, 1, 0xe9f9062453ccbf62ull },
    { 786, 1, 0x4779eb7561105d0cull }, { 786, 1, 0x06af735e67667e11ull }, { 786, 1, 0xd0647c27611d25f0ull },
};
static const StRecorded PAUSE_STARTER[] = {
    { 786, 1, 0x752cbed68cab1d34ull }, { 786, 1, 0x1b586a89d76315a5ull }, { 786, 1, 0xe9f9062453ccbf62ull },
    { 786, 1, 0x4779eb7561105d0cull }, { 786, 1, 0x06af735e67667e11ull }, { 786, 1, 0xd0647c27611d25f0ull },
};
static const StGame PAUSE_GAMES[] = {
    { "PERDIA SAMPLE", PAUSE_SAMPLE, (int)SDL_arraysize(PAUSE_SAMPLE) },
    { "PERDIA STARTER", PAUSE_STARTER, (int)SDL_arraysize(PAUSE_STARTER) },
};

static const StRecorded SETTINGS_SAMPLE[] = {
    { 4152, 1, 0xe1074c958fb2ee6dull }, { 4014, 1, 0xb312e372d11bf8eeull }, { 4044, 1, 0x0b5dfc8ea05dafbaull },
    { 4038, 1, 0xa066e77924f27dbdull }, { 4008, 1, 0x753be116604ddd8full }, { 4074, 1, 0xda673f33e4db3261ull },
    { 4038, 1, 0x7fba71d3503e7fa5ull }, { 4038, 1, 0x122cfd1bc804e517ull },
};
static const StRecorded SETTINGS_STARTER[] = {
    { 4152, 1, 0xe1074c958fb2ee6dull }, { 4014, 1, 0xb312e372d11bf8eeull }, { 4044, 1, 0x0b5dfc8ea05dafbaull },
    { 4038, 1, 0xa066e77924f27dbdull }, { 4008, 1, 0x753be116604ddd8full }, { 4074, 1, 0xda673f33e4db3261ull },
    { 4038, 1, 0x7fba71d3503e7fa5ull }, { 4038, 1, 0x122cfd1bc804e517ull },
};
static const StGame SETTINGS_GAMES[] = {
    { "PERDIA SAMPLE", SETTINGS_SAMPLE, (int)SDL_arraysize(SETTINGS_SAMPLE) },
    { "PERDIA STARTER", SETTINGS_STARTER, (int)SDL_arraysize(SETTINGS_STARTER) },
};

static const StRecorded ACCESS_SAMPLE[] = {
    { 3822, 1, 0xdd91ae55d757dc2dull }, { 4086, 1, 0xab7616c3d042108dull }, { 3936, 1, 0xa84be689bb0be135ull },
    { 3414, 1, 0x25557e85e69ed247ull }, { 3678, 1, 0xaf50cdeac3e8786eull }, { 3720, 1, 0xf0e00b9466e379b6ull },
    { 2844, 1, 0x89370a0a460d20bbull },
};
static const StRecorded ACCESS_STARTER[] = {
    { 3822, 1, 0xdd91ae55d757dc2dull }, { 4086, 1, 0xab7616c3d042108dull }, { 3936, 1, 0xa84be689bb0be135ull },
    { 3414, 1, 0x25557e85e69ed247ull }, { 3678, 1, 0xaf50cdeac3e8786eull }, { 3720, 1, 0xf0e00b9466e379b6ull },
    { 2844, 1, 0x89370a0a460d20bbull },
};
static const StGame ACCESS_GAMES[] = {
    { "PERDIA SAMPLE", ACCESS_SAMPLE, (int)SDL_arraysize(ACCESS_SAMPLE) },
    { "PERDIA STARTER", ACCESS_STARTER, (int)SDL_arraysize(ACCESS_STARTER) },
};

static const StRecorded CONTROLS_SAMPLE[] = {
    { 4968, 1, 0x903b7fc73f4a64e9ull }, { 4992, 1, 0x3345d9777fa46868ull }, { 4968, 1, 0x8daa7040e73944c5ull },
    { 4968, 1, 0x91a9f79565fe2a85ull }, { 4980, 1, 0x84b6a7f3339b8a7full }, { 6078, 1, 0x1b2fbbd2d772db56ull },
    { 5832, 1, 0x05db009891a0a9f9ull }, { 4968, 1, 0x8cf4400e34f86f22ull },
};
static const StRecorded CONTROLS_STARTER[] = {
    { 4968, 1, 0x903b7fc73f4a64e9ull }, { 4992, 1, 0x3345d9777fa46868ull }, { 4968, 1, 0x8daa7040e73944c5ull },
    { 4968, 1, 0x91a9f79565fe2a85ull }, { 4980, 1, 0x84b6a7f3339b8a7full }, { 6078, 1, 0x1b2fbbd2d772db56ull },
    { 5832, 1, 0x05db009891a0a9f9ull }, { 4968, 1, 0x8cf4400e34f86f22ull },
};
static const StGame CONTROLS_GAMES[] = {
    { "PERDIA SAMPLE", CONTROLS_SAMPLE, (int)SDL_arraysize(CONTROLS_SAMPLE) },
    { "PERDIA STARTER", CONTROLS_STARTER, (int)SDL_arraysize(CONTROLS_STARTER) },
};

static const StRecorded LAUNCH_SAMPLE[] = {
    { 4602, 1, 0x5157db8c65588407ull }, { 3942, 1, 0x35e9bcd28af189c5ull }, { 4134, 1, 0x92f5e81377039060ull },
    { 7434, 56, 0xf0f2c4276dc701d7ull }, { 5052, 1, 0xd38566f6e2cecb8dull }, { 5178, 1, 0xb52912ac607674b4ull },
    { 7878, 56, 0x28a0df2e0a9c75feull }, { 0, 0, 0 },
};
static const StRecorded LAUNCH_STARTER[] = {
    { 4554, 1, 0xdeb81c7f4be171bdull }, { 4590, 1, 0x048c9e6163866831ull }, { 4566, 1, 0x91bfe0a05c61927full },
    { 7494, 54, 0xbb0abec9f0ee52b6ull }, { 5022, 1, 0xc15496054b2f6715ull }, { 5058, 1, 0xdfcf25f4996428c5ull },
    { 7938, 54, 0xa47068ea76cd9e7full }, { 0, 0, 0 },
};
static const StRecorded LAUNCH_ORBIT[] = {
    { 15060, 1, 0x487eab27d32b14d8ull }, { 14022, 1, 0x0827c3cf431e3c9full }, { 14448, 1, 0x0fbfc602267fdf12ull },
    { 14154, 3, 0xe3101151bfdb0304ull }, { 12606, 1, 0x15902042efe29895ull }, { 11280, 1, 0x7af9ba82b08b3039ull },
    { 9972, 3, 0x7ae8898de436588cull }, { 0, 0, 0 },
};
static const StGame LAUNCH_GAMES[] = {
    { "PERDIA SAMPLE", LAUNCH_SAMPLE, (int)SDL_arraysize(LAUNCH_SAMPLE) },
    { "PERDIA STARTER", LAUNCH_STARTER, (int)SDL_arraysize(LAUNCH_STARTER) },
    { "PERDIA ORBIT", LAUNCH_ORBIT, (int)SDL_arraysize(LAUNCH_ORBIT) },
};

/* ---- The cases -------------------------------------------------------------------- */

/* Each xx_case(k) puts the App in case k of that screen (after its 'enter'). */

static void pause_case(int k)
{
    st_app.screens.pause.menu.selected = k % 3;
}

static void settings_case(int k)
{
    Settings *s = &st_app.save.settings;
    Menu *m = &st_app.screens.settings.menu;
    static const int ROWS[CASES] = { 0, 4, 5, 8, 11, 0, 0, 0 };   /* the last three are set below */
    m->selected = k == 5 ? m->count - 3 : k == 6 ? m->count - 2 : k == 7 ? m->count - 1 : SDL_min(ROWS[k], m->count - 1);
    s->sprites = s->bloom = s->vsync = (k % 2) == 1;
    s->background = s->render_native = (k % 3) == 1;
    s->master_volume = k % (SAVE_VOLUME_STEPS + 1);
    s->music_volume = (k * 3) % (SAVE_VOLUME_STEPS + 1);
    s->frame_cap = k % PACE_CAP_COUNT;
    for (int g = 0; g < save_game_settings(); g++) s->game[g] = k % save_game_setting_count(g);
}

static void access_case(int k)
{
    Settings *s = &st_app.save.settings;
    st_app.screens.access.menu.selected = k % st_app.screens.access.menu.count;
    s->reduce_flashing = s->autofire = (k % 2) == 1;
    s->colour_aid = s->hud_large = (k % 3) == 1;
    s->game_speed = k % SAVE_SPEED_STEPS;
    s->shake = k % (SAVE_SHAKE_STEPS + 1);
}

static void controls_case(int k)
{
    ControlsScreen *c = &st_app.screens.controls;
    const int last = c->menu.count - 1;
    /*                              the device row, a key, the mouse slot, listening for a key, for a click, the pad's page, for a button, BACK */
    static const int  ROW[CASES]    = { 0, 1, 2, 1, 1, 2, 1, -1 };
    static const int  SLOT[CASES]   = { 0, 1, 2, 0, 2, 1, 0, 0 };
    static const bool LISTEN_[CASES] = { false, false, false, true, true, false, true, false };
    static const bool PAD[CASES]    = { false, false, false, false, false, true, true, false };
    c->menu.selected = ROW[k] < 0 ? last : SDL_min(ROW[k], last);
    c->slot = SLOT[k];
    c->listening = LISTEN_[k];
    c->pad = PAD[k];
    if (k == 2) c->menu.selected = last - 1;   /* RESET DEFAULTS */
}

static void launch_case(int k)
{
    Settings *s = &st_app.save.settings;
    st_app.screens.launch.menu.selected = k % 4;
    s->ship = k % SHIP_COUNT;
    s->difficulty = k % DIFFICULTY_COUNT;
    s->mode = k == 7 ? (int)MODE_DAILY : (int)MODE_CLASSIC;   /* (the Daily case shows today's date: compared, not recorded) */
    st_app.dev_unlock_all = k >= 4;
    st_art(k == 3 || k == 6);
}

/* One screen: its state entered, the table checked (tests/screen_test.h),
 * then each case compared with the reference if the table is the default. */
static void run_screen(const StScreen *sc, int cases, void (*set)(int), void (*old)(App *, float), const StGame *games, int game_count)
{
    sc->def->enter(&st_app);
    set(0);
    const bool is_default = st_table_checks(sc);
    for (int k = 0; k < cases; k++) {
        set(k);
        if (is_default) {
            CHECK(st_same(sc->name, k, TICKS[k], old, sc->def->draw, st_recorded(games, game_count, k)) > 100);
        } else {   /* the game's own table: it draws, and loses nothing */
            st_clock(TICKS[k]);
            sc->def->draw(&st_app, 0.0f);
            CHECK(renderer_stats(&st_app.renderer).vertices > 100 && renderer_stats(&st_app.renderer).dropped == 0);
        }
    }
    st_art(false);
}

/* The accessibility screen's rows: every option but those the game's
 * GAME_ACCESS_NO_* switches turn off, in order, BACK last; its menu has
 * exactly those rows. */
static void test_access_rows(void)
{
    int want = ACCESS_ROWS_MAX;
#ifdef GAME_ACCESS_NO_AUTOFIRE
    want--;
#endif
#ifdef GAME_ACCESS_NO_COLOUR_AID
    want--;
#endif
#ifdef GAME_ACCESS_NO_HUD_SIZE
    want--;
#endif
    int rows[ACCESS_ROWS_MAX], again[ACCESS_ROWS_MAX];
    const int n = access_rows(rows);
    CHECK(n == want && n == AC_rows(again) && rows[n - 1] == AC_ITEM_BACK);
    for (int i = 0; i < n; i++) CHECK(rows[i] == again[i] && (i == 0 || rows[i] > rows[i - 1]));
    STATE_DEF_ACCESS.enter(&st_app);
    CHECK(st_app.screens.access.menu.count == n);
}

int main(void)
{
    printf("test_screens_menus\n");
    st_app.unattended = true;   /* no player file is written */
    save_defaults(&st_app.save);
    st_bindings();
    Screens *s = &st_app.screens;
    const StScreen pause    = { "pause", SCREEN_PAUSE, &STATE_DEF_PAUSE, &s->pause.layout, &s->pause.menu, pause_layout_default, false };
    const StScreen settings = { "settings", SCREEN_SETTINGS, &STATE_DEF_SETTINGS, &s->settings.layout, &s->settings.menu, settings_layout_default, false };
    const StScreen access   = { "access", SCREEN_ACCESS, &STATE_DEF_ACCESS, &s->access.layout, &s->access.menu, access_layout_default, false };
    const StScreen controls = { "controls", SCREEN_CONTROLS, &STATE_DEF_CONTROLS, &s->controls.layout, &s->controls.menu, controls_layout_default, true };
    const StScreen launch   = { "launch", SCREEN_LAUNCH, &STATE_DEF_LAUNCH, &s->launch.layout, &s->launch.menu, launch_layout_default, false };
    run_screen(&pause, 6, pause_case, PA_pause_draw, PAUSE_GAMES, (int)SDL_arraysize(PAUSE_GAMES));
    run_screen(&settings, 8, settings_case, SE_settings_draw, SETTINGS_GAMES, (int)SDL_arraysize(SETTINGS_GAMES));
    test_access_rows();
    run_screen(&access, 7, access_case, AC_access_draw, ACCESS_GAMES, (int)SDL_arraysize(ACCESS_GAMES));
    CO_build_rows();
    run_screen(&controls, 8, controls_case, CO_controls_draw, CONTROLS_GAMES, (int)SDL_arraysize(CONTROLS_GAMES));
    run_screen(&launch, 8, launch_case, LA_launch_draw, LAUNCH_GAMES, (int)SDL_arraysize(LAUNCH_GAMES));
    return test_finish();
}
