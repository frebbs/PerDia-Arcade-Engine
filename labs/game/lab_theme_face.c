/* =============================================================================
 * game/lab_theme_face.c: the THEME FACE lab (see lab_theme_face.h)
 *
 * The draw makes a copy of the theme in use, changes only its face,
 * heading face and layer to the state's look, sets it (ui_theme_set), draws
 * the page, and sets the copy back. The page is drawn exactly as the
 * engine's screens draw: parts from screen_part, drawn with
 * screen_words_draw; a screen's own words with screen_text.
 * ============================================================================= */

#include "game/lab_theme_face.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "render/font.h"
#include "ui/screen_layout.h"
#include "ui/theme.h"

/* The lab's numbers: screen units. */
static const float HEADING_Y    = 170.0f;   /* the heading's top */
static const float HEADING_SIZE = 72.0f;
static const float MENU_X       = 560.0f;   /* the menu's rows: their middle line, top, size and spacing */
static const float MENU_TOP     = 360.0f;
static const float MENU_SIZE    = 34.0f;
static const float MENU_STEP    = 56.0f;
static const float TABLE_X      = 1180.0f;  /* the score table: its left edge (the rank's right edge), top ... */
static const float TABLE_TOP    = 360.0f;
static const float TABLE_SIZE   = 28.0f;
static const float TABLE_STEP   = 46.0f;
static const float SCORE_X      = 1620.0f;  /* ... and the scores' right edge */
static const float DEMO_Y       = 880.0f;   /* the DEMO label's top */
static const float DEMO_SIZE    = 30.0f;
static const float HELP_Y       = 980.0f;
static const float HELP_SIZE    = 22.0f;

/* The four looks: their names, faces and layers. */
static const char *const LOOK_NAMES[LAB_THEME_FACE_LOOKS] = {
    "DISPLAY FACE, IN THE SCENE (THE DEFAULT)", "ROUND FACE, IN THE SCENE", "READING FACE, INTERFACE LAYER",
    "REAL FONT, INTERFACE LAYER",
};
static const MenuFace LOOK_FACES[LAB_THEME_FACE_LOOKS] = {
    MENU_FACE_DISPLAY, MENU_FACE_ROUND, MENU_FACE_READING, MENU_FACE_REAL,
};
static const MenuFace LOOK_HEADINGS[LAB_THEME_FACE_LOOKS] = {
    MENU_FACE_DISPLAY, MENU_FACE_ROUND, MENU_FACE_READING, MENU_FACE_REAL_BOLD,
};
static const RenderLayer LOOK_LAYERS[LAB_THEME_FACE_LOOKS] = {
    RENDER_LAYER_SCENE, RENDER_LAYER_SCENE, RENDER_LAYER_UI, RENDER_LAYER_UI,
};

void lab_theme_face_start(LabThemeFace *s, Uint64 seed)
{
    (void)seed;   /* no randomness here */
    s->look = 0;
}

void lab_theme_face_update(LabThemeFace *s, const LabTick *t)
{
    if (!input_pressed(t->in, ACTION_FIRE)) return;
    s->look = (s->look + 1) % LAB_THEME_FACE_LOOKS;
    s->presses++;
}

/* The heading and the menu's rows, made as a screen's table makes them. */
static void draw_parts(Renderer *r)
{
    const ScreenPart heading = screen_part(SCREEN_PART_HEADING, 0, HUD_TOP_CENTRE, vec2(0.0f, HEADING_Y), HEADING_SIZE);
    screen_words_draw(r, &heading.words, "THEME FACE", vec2((float)GAME_WIDTH * 0.5f, HEADING_Y), HEADING_SIZE,
                      FONT_ALIGN_CENTER, 1.0f);
    static const char *const ROWS[] = { "PLAY", "HOW TO PLAY", "HIGH SCORES", "SETTINGS", "QUIT" };
    for (int i = 0; i < (int)(sizeof ROWS / sizeof ROWS[0]); i++) {
        ScreenPart row = screen_part(SCREEN_PART_TEXT, 0, HUD_TOP_LEFT, vec2(MENU_X, 0.0f), MENU_SIZE);
        row.words.role = i == 0 ? SCREEN_ROLE_SELECTED : SCREEN_ROLE_ITEM;
        screen_words_draw(r, &row.words, ROWS[i], vec2(MENU_X, MENU_TOP + MENU_STEP * (float)i), MENU_SIZE,
                          FONT_ALIGN_CENTER, 1.0f);
    }
}

/* A score table and the DEMO label, drawn as a screen draws its own words. */
static void draw_own_words(Renderer *r)
{
    const UiTheme *t = ui_theme();
    screen_text(r, "NAME", vec2(TABLE_X + 30.0f, TABLE_TOP - TABLE_STEP), TABLE_SIZE * 0.7f, FONT_ALIGN_LEFT, t->hint);
    screen_text(r, "SCORE", vec2(SCORE_X, TABLE_TOP - TABLE_STEP), TABLE_SIZE * 0.7f, FONT_ALIGN_RIGHT, t->hint);
    static const char *const NAMES[] = { "ADA", "BOB", "CY", "DEE", "EVE" };
    for (int i = 0; i < (int)(sizeof NAMES / sizeof NAMES[0]); i++) {
        char text[16];   /* snprintf never writes past 'sizeof text' bytes */
        const float y = TABLE_TOP + TABLE_STEP * (float)i;
        const Color c = i == 0 ? t->best : t->row;
        snprintf(text, sizeof text, "%d", i + 1);
        screen_text(r, text, vec2(TABLE_X, y), TABLE_SIZE, FONT_ALIGN_RIGHT, c);
        screen_text(r, NAMES[i], vec2(TABLE_X + 30.0f, y), TABLE_SIZE, FONT_ALIGN_LEFT, c);
        snprintf(text, sizeof text, "%07d", 98000 - i * 12345);
        screen_text(r, text, vec2(SCORE_X, y), TABLE_SIZE, FONT_ALIGN_RIGHT, c);
    }
    const float demo_w = screen_text_width("DEMO", DEMO_SIZE);
    const float left = (float)GAME_WIDTH * 0.5f - (demo_w + 24.0f + screen_text_width("PRESS ANY KEY", DEMO_SIZE * 0.6f)) * 0.5f;
    screen_text(r, "DEMO", vec2(left, DEMO_Y), DEMO_SIZE, FONT_ALIGN_LEFT, t->heading);
    screen_text(r, "PRESS ANY KEY", vec2(left + demo_w + 24.0f, DEMO_Y + DEMO_SIZE * 0.2f), DEMO_SIZE * 0.6f,
                FONT_ALIGN_LEFT, t->subtitle);
}

void lab_theme_face_draw(const LabThemeFace *s, Renderer *r, float alpha, float time)
{
    (void)alpha;
    (void)time;
    const UiTheme before = *ui_theme();   /* a copy: put back after the page */
    UiTheme look = before;
    const int k = SDL_clamp(s->look, 0, LAB_THEME_FACE_LOOKS - 1);
    look.face = LOOK_FACES[k];
    look.heading_face = LOOK_HEADINGS[k];
    look.layer = LOOK_LAYERS[k];
    ui_theme_set(&look);
    draw_parts(r);
    draw_own_words(r);
    ui_theme_set(&before);
    char help[96];
    snprintf(help, sizeof help, "FIRE: THE NEXT LOOK.  NOW: %s", LOOK_NAMES[k]);
    font_draw_text(r, help, vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, before.hint);
}

void lab_theme_face_bot(const LabThemeFace *s, Input *in, Uint64 tick)
{
    (void)s;
    in->down[ACTION_FIRE] = (tick % 120) < 3;   /* a short tap every two seconds */
}
