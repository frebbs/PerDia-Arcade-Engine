/* =============================================================================
 * game/lab_title_layout.c: the TITLE LAYOUT lab (see lab_title_layout.h)
 *
 * build makes the table: the engine's default title from the tuned numbers
 * (as states/title.c gets it), rearranged by one of ui/title_layout.h's
 * layouts, its words restyled, a GAME part added where there is room, and
 * (two of the layouts) its BACKDROP part given a backdrop drawn in code
 * (ui/ui_backdrop.h): stars under the left layout, the grid under the poster.
 * The update places the lab's Menu by that table, so the pointer's boxes
 * are where the rows are drawn. The draw fills a ScreenContent with words
 * made up here and has the table drawn inside a smaller frame
 * (renderer_push_scale), the way the engine's title draws it full size.
 * ============================================================================= */

#include "game/lab_title_layout.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "core/tuning.h"   /* tune.title_*: the title's own numbers */
#include "render/font.h"
#include "render/neon.h"
#include "ui/title_layout.h"

enum { LAYOUT_DEFAULT, LAYOUT_LEFT, LAYOUT_LOW, LAYOUT_POSTER };
enum { STYLE_ARCADE, STYLE_ROUND, STYLE_REAL };
enum { PART_SHAPE = 1 };   /* the GAME part's id: a game numbers its own parts */
enum { ROW_COUNT = 5 };

/* The lab's numbers: screen units, seconds and radians. */
static const float FRAME_SCALE  = 0.8f;      /* the title is drawn this much smaller ... */
static const float FRAME_X      = 960.0f;    /* ... about this point: the bottom's middle */
static const float FRAME_Y      = 1080.0f;
static const float STATUS_Y     = 112.0f;    /* the lab's own two lines, between its header and the frame */
static const float STATUS_SIZE  = 24.0f;
static const float HELP_Y       = 160.0f;
static const float HELP_SIZE    = 20.0f;
static const float FLASH_TIME   = 0.5f;      /* seconds a choice's flash lasts */
static const float SPIN_RATE    = 0.8f;      /* the GAME part's turn, radians a second */
static const float PUSH         = 0.5f;      /* how far up / down counts as a step */
static const Uint32 BACKDROP_SEED = 7u;      /* which field of stars the left layout lies over */

/* Colours: art direction, so they stay in code. */
static const Color FRAME    = { 0.25f, 0.35f, 0.5f, 1.0f };
static const Color STATUS   = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color HELP     = { 0.55f, 0.7f, 0.85f, 1.0f };
static const Color SHAPE    = { 0.45f, 1.0f, 0.45f, 1.0f };
static const Color GOLD     = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color ORANGE   = { 1.0f, 0.4f, 0.15f, 1.0f };
static const Color SHADOW   = { 0.0f, 0.0f, 0.0f, 0.7f };
static const Color PAPER    = { 0.92f, 0.95f, 1.0f, 1.0f };

static const char *const LAYOUT_NAMES[LAB_TITLE_LAYOUTS] = { "DEFAULT", "LEFT", "LOW", "POSTER" };
static const char *const STYLE_NAMES[LAB_TITLE_STYLES] = { "DISPLAY FACE IN THE SCENE", "ROUND FACE - GRADIENT - SHADOW",
                                                           "REAL FONT IN THE INTERFACE LAYER" };
static const char *const ROWS[ROW_COUNT] = { "NEW GAME", "CONTINUE", "ACHIEVEMENTS", "SETTINGS", "QUIT" };

/* The engine's tuned title numbers, as core/app.h's app_title_numbers
 * gives them to the title state (a lab has no App to ask). */
static void tuned_numbers(TitleNumbers *n)
{
    n->logo_y = tune.title_logo_y;                   n->logo_size = tune.title_logo_size;
    n->logo_margin = tune.title_logo_margin;         n->logo_line_y = tune.title_logo_line_y;
    n->logo_line_width = tune.title_logo_line_width; n->logo_line_dim = tune.title_logo_line_dim;
    n->sweep_y = tune.title_sweep_y;                 n->sweep_width = tune.title_sweep_width;
    n->sweep_height = tune.title_sweep_height;       n->sweep_angle = tune.title_sweep_angle;
    n->sweep_margin = tune.title_sweep_margin;       n->subtitle_y = tune.title_subtitle_y;
    n->subtitle_size = tune.title_subtitle_size;     n->menu_y = tune.title_menu_y;
    n->menu_width = tune.title_menu_width;           n->row_height = tune.title_row_height;
    n->hiscore_y = tune.title_hiscore_y;             n->hiscore_size = tune.title_hiscore_size;
    n->hint_y = tune.title_hint_y;                   n->hint_size = tune.title_hint_size;
}

/* One part's words in the lab's style 'style'. */
static void restyle(ScreenPart *p, int style)
{
    const bool heading = p->kind == SCREEN_PART_HEADING;
    if (style == STYLE_ROUND) {
        p->words.face = SCREEN_FACE_ROUND;
        p->words.style.shadow = SHADOW;
        if (heading) {   /* its own colours, top to bottom, and bolder */
            p->words.role = SCREEN_ROLE_OWN;
            p->words.color = GOLD;
            p->words.style.color_low = ORANGE;
            p->words.style.weight = 1.6f;
        }
    } else if (style == STYLE_REAL) {
        p->words.face = heading ? SCREEN_FACE_REAL_BOLD : SCREEN_FACE_REAL;
        p->words.layer = RENDER_LAYER_UI;   /* after the bloom: crisp */
        if (heading) {
            p->words.role = SCREEN_ROLE_OWN;
            p->words.color = PAPER;
            p->words.lit = false;   /* nothing blooms in the interface: a steady white */
        }
    }
}

void lab_title_layout_build(const LabTitleLayout *s, ScreenLayout *l)
{
    TitleNumbers n;
    tuned_numbers(&n);
    title_layout_default(l, &n);
    switch (s->which) {
    case LAYOUT_LEFT:   title_layout_left(l); break;
    case LAYOUT_LOW:    title_layout_low(l); break;
    case LAYOUT_POSTER: title_layout_poster(l); break;
    default:            break;
    }
    /* A backdrop drawn in code: the BACKDROP part carries the picture itself
     * (a UiBackdrop, a small value) and the table draws it at the screen's
     * clock. The default and the low layout keep the game's backdrop (the
     * lab has none: nothing is drawn). */
    ScreenPart *back = screen_layout_part(l, SCREEN_PART_BACKDROP, -1);
    if (back != NULL && (s->which == LAYOUT_LEFT || s->which == LAYOUT_POSTER)) {
        back->backdrop = SCREEN_BACKDROP_CODE;
        back->code = s->which == LAYOUT_LEFT ? ui_backdrop_stars(BACKDROP_SEED) : ui_backdrop_grid();
    }
    for (int i = 0; i < l->count; i++) restyle(&l->parts[i], s->style);
    /* Words of the lab's own: a TEXT part carries them itself. */
    ScreenPart credit = screen_part(SCREEN_PART_TEXT, 0, HUD_TOP_RIGHT, vec2(-60.0f, 40.0f), 18.0f);
    screen_part_set_text(&credit, "V 1.0  A TEXT PART");
    credit.words.role = SCREEN_ROLE_HINT;
    restyle(&credit, s->style);
    if (s->which != LAYOUT_POSTER) screen_layout_add(l, &credit);   /* (the poster has its hi-score there) */

    /* The GAME part, where the layout leaves room: its box's middle and size. */
    static const float BOX[LAB_TITLE_LAYOUTS][4] = {
        { 0.0f, 0.0f, 0.0f, 0.0f }, { 360.0f, 0.0f, 760.0f, 640.0f }, { 0.0f, -20.0f, 900.0f, 460.0f }, { -360.0f, -200.0f, 760.0f, 520.0f },
    };
    if (BOX[s->which][2] > 0.0f) {
        ScreenPart shape = screen_part(SCREEN_PART_GAME, PART_SHAPE, HUD_CENTRE, vec2(BOX[s->which][0], BOX[s->which][1]), 0.0f);
        shape.width = BOX[s->which][2];
        shape.height = BOX[s->which][3];
        screen_layout_add(l, &shape);
        /* Drawn straight after the backdrop, under the words: the order is the table's. */
        screen_layout_move(l, l->count - 1, screen_layout_find(l, SCREEN_PART_BACKDROP, -1) + 1);
    }
}

Vec2 lab_title_layout_to_screen(Vec2 p)
{
    return vec2(FRAME_X + (p.x - FRAME_X) * FRAME_SCALE, FRAME_Y + (p.y - FRAME_Y) * FRAME_SCALE);
}

void lab_title_layout_start(LabTitleLayout *s, Uint64 seed)
{
    (void)seed;   /* nothing random here */
    menu_init(&s->menu, ROW_COUNT, 0);
}

void lab_title_layout_update(LabTitleLayout *s, const LabTick *t)
{
    s->prev_spin = s->spin;
    s->spin += SPIN_RATE * t->dt;
    if (s->spin > 2.0f * SDL_PI_F) {   /* kept within a turn, both together so the drawing's blend never jumps */
        s->spin -= 2.0f * SDL_PI_F;
        s->prev_spin -= 2.0f * SDL_PI_F;
    }
    s->flash = SDL_max(0.0f, s->flash - t->dt / FLASH_TIME);

    if (input_pressed(t->in, ACTION_FIRE)) {   /* (FIRE also confirms in a menu: here it is the lab's, so the menu is not asked this tick) */
        s->which = (s->which + 1) % LAB_TITLE_LAYOUTS;
        s->steps++;
        lab_emit(t, EVT_LAB_CHANGED, s->which, FRAME_X);
        return;
    }
    if (input_pressed(t->in, ACTION_ALT)) {
        s->style = (s->style + 1) % LAB_TITLE_STYLES;
        lab_emit(t, EVT_LAB_CHANGED, s->style, FRAME_X);
        return;
    }

    /* The menu, placed by the table as it is now. */
    ScreenLayout layout;   /* made afresh on the stack each tick: a few kilobytes, gone after */
    lab_title_layout_build(s, &layout);
    screen_layout_place_menu(&layout, &s->menu);
    /* The menu reads an Input: a COPY of the tick's, with the pointer moved
     * from the real screen into the framed title's own units, and the
     * lab's up / down (the arrows or W / S) as the menu's. */
    Input in = *t->in;
    in.mouse_x = FRAME_X + (in.mouse_x - FRAME_X) / FRAME_SCALE;
    in.mouse_y = FRAME_Y + (in.mouse_y - FRAME_Y) / FRAME_SCALE;
    const float y = in.axis[AXIS_LOOK_Y] + in.axis[AXIS_MOVE_Y];
    if (in.menu_y == 0.0f) in.menu_y = y > PUSH ? 1.0f : (y < -PUSH ? -1.0f : 0.0f);
    switch (menu_update(&s->menu, &in, t->dt)) {
    case MENU_EVENT_MOVED:
        lab_emit(t, EVT_LAB_PING, s->menu.selected, FRAME_X);
        break;
    case MENU_EVENT_CONFIRM:
        s->chosen = s->menu.selected;
        s->choices++;
        s->flash = 1.0f;
        lab_emit(t, EVT_LAB_BOOM, s->chosen, FRAME_X);
        break;
    default:
        break;
    }
}

/* What the GAME part's callback is handed through 'user'. */
typedef struct ShapeDraw {
    float spin;
} ShapeDraw;

/* The GAME part, as a game's GAME_SCREEN_DRAW would draw its own: a shape
 * turning in the middle of the box the layout gives it, and the box's corners. */
static void draw_shape(Renderer *r, int part_id, ScreenBox box, float time, void *user)
{
    (void)time;
    if (part_id != PART_SHAPE) return;
    const ShapeDraw *d = user;
    const Vec2 mid = vec2(box.x + box.w * 0.5f, box.y + box.h * 0.5f);
    const float radius = SDL_min(box.w, box.h) * 0.36f;
    neon_ngon(r, mid, radius, 6, d->spin, 4.0f, SHAPE);
    neon_ngon(r, mid, radius * 0.55f, 3, -d->spin * 1.5f, 3.0f, color_scale(SHAPE, 0.6f));
    const float tick = 28.0f;   /* the length of each corner mark */
    for (int c = 0; c < 4; c++) {
        const float x = (c % 2 == 0) ? box.x : box.x + box.w, y = (c < 2) ? box.y : box.y + box.h;
        const float dx = (c % 2 == 0) ? tick : -tick, dy = (c < 2) ? tick : -tick;
        neon_line(r, vec2(x, y), vec2(x + dx, y), 2.0f, color_scale(SHAPE, 0.4f));
        neon_line(r, vec2(x, y), vec2(x, y + dy), 2.0f, color_scale(SHAPE, 0.4f));
    }
}

void lab_title_layout_draw(const LabTitleLayout *s, Renderer *r, float alpha, float time)
{
    char text[128];
    snprintf(text, sizeof text, "LAYOUT %d/%d: %s     WORDS: %s", s->which + 1, LAB_TITLE_LAYOUTS, LAYOUT_NAMES[s->which], STYLE_NAMES[s->style]);
    font_draw_text(r, text, vec2(FRAME_X, STATUS_Y), STATUS_SIZE, FONT_ALIGN_CENTER, STATUS);
    font_draw_text(r, "FIRE: LAYOUT   ALT: WORDS   UP / DOWN OR POINTER: MENU   ENTER / CLICK: CHOOSE", vec2(FRAME_X, HELP_Y),
                   HELP_SIZE, FONT_ALIGN_CENTER, HELP);

    ScreenLayout layout;
    lab_title_layout_build(s, &layout);
    Menu menu = s->menu;   /* a copy to place: the draw only reads the state */
    screen_layout_place_menu(&layout, &menu);

    char chosen[48];
    if (s->choices > 0) snprintf(chosen, sizeof chosen, "CHOSEN: %s  (%d)", ROWS[s->chosen], s->choices);
    else snprintf(chosen, sizeof chosen, "HI SCORE CLASSIC NORMAL  ... 0000000");
    MenuItemView items[ROW_COUNT];
    SDL_memset(items, 0, sizeof items);
    for (int i = 0; i < ROW_COUNT; i++) items[i].label = ROWS[i];
    items[2].value = "3/12";
    ShapeDraw shape = { .spin = s->prev_spin + (s->spin - s->prev_spin) * alpha };
    const ScreenContent content = {
        .heading = "NEON LAYOUT",
        .hint    = "ARROWS: CHOOSE   ENTER: OK",
        .words   = { [TITLE_TEXT_TAGLINE] = "A TITLE MADE OF PARTS", [TITLE_TEXT_HISCORE] = chosen },
        .menu    = &menu,
        .items   = items,
        .light   = 1.15f + 0.15f * SDL_sinf(time * 1.4f) + 0.6f * s->flash,
        .sweep   = -1.0f,   /* (the sweep needs the App's dot picture: the engine's title has it) */
        .time    = time,
        .draw_game = draw_shape,
        .user    = &shape,
    };

    /* The whole title, smaller, about the bottom's middle; its frame first. */
    const RendererScale before = renderer_push_scale(r, vec2(FRAME_X, FRAME_Y), FRAME_SCALE);
    const float w = (float)GAME_WIDTH, h = (float)GAME_HEIGHT;
    neon_line(r, vec2(0.0f, 0.0f), vec2(w, 0.0f), 2.0f, FRAME);
    neon_line(r, vec2(0.0f, 0.0f), vec2(0.0f, h), 2.0f, FRAME);
    neon_line(r, vec2(w, 0.0f), vec2(w, h), 2.0f, FRAME);
    screen_layout_draw(r, &layout, &content);
    renderer_pop_scale(r, before);
}

void lab_title_layout_bot(const LabTitleLayout *s, Input *in, Uint64 tick)
{
    (void)s;   /* the script is the clock's */
    const Uint64 beat = tick % 40;
    in->axis[AXIS_LOOK_Y] = beat < 4 ? 1.0f : 0.0f;                       /* a short push down the menu */
    in->down[ACTION_FIRE] = (tick % 130) >= 120 && (tick % 130) < 123;    /* the next layout */
    in->down[ACTION_ALT]  = (tick % 330) >= 300 && (tick % 330) < 303;    /* the next words */
}
