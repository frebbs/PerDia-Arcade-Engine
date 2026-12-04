/* =============================================================================
 * game/lab_trackpad.c: the TRACKPAD lab (see lab_trackpad.h)
 *
 * The rules (start, update) read only the LabTick's Input: Input.wheel,
 * Input.wheel_x and Input.pinch, which the engine fills from SDL's wheel
 * and pinch events once a tick (input/input.c). They pan and zoom a map
 * and keep the readings for the drawing. The drawing shows the map, then
 * the readings raw, so a person with a trackpad can see what each gesture
 * gives a game: its size, its sign, how it arrives tick by tick.
 * ============================================================================= */

#include "game/lab_trackpad.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: screen units, map units, seconds. */
static const float PAN_PER_NOTCH = 60.0f;    /* screen units the map moves for one wheel notch */
static const float WHEEL_ZOOM    = 0.15f;    /* ALT + one notch: the log of the zoom (about 16%) */
static const float KEY_PAN       = 700.0f;   /* WASD: screen units a second */
static const float KEY_ZOOM      = 1.2f;     /* the arrows: the log of the zoom a second */
static const float ZOOM_START    = 40.0f;    /* screen units per map unit */
static const float ZOOM_MIN      = 4.0f;
static const float ZOOM_MAX      = 400.0f;
static const float LAMP_TIME     = 0.4f;     /* seconds a lamp takes to fade */
static const float MAP_LEFT = 60.0f, MAP_RIGHT = 1150.0f, MAP_TOP = 130.0f, MAP_BOTTOM = 900.0f;
static const float TILE = 24.0f;            /* the landmarks repeat every TILE map units, both ways */
static const float LABEL_MIN_ZOOM = 12.0f;  /* their names show from this zoom on */
static const float MINOR_MIN_GAP = 14.0f;    /* the 1-unit grid shows when its lines are this far apart */
static const float READ_LEFT  = 1230.0f;     /* the readings' column */
static const float READ_RIGHT = 1860.0f;
static const float READ_TOP   = 130.0f;
static const float READ_STEP  = 235.0f;      /* from one reading's block to the next */
static const float BAR_HEIGHT = 34.0f;
static const float TRACE_HEIGHT = 90.0f;
static const float LAMP_Y     = 845.0f;
static const float HELP_Y     = 920.0f;
static const float TEXT_SIZE  = 22.0f;
static const float SMALL_SIZE = 16.0f;

/* Each reading: its name, what it is, and how far its bar reaches. */
static const char *const READING_NAME[TRACKPAD_READINGS] = { "WHEEL", "WHEEL X", "PINCH" };
static const char *const READING_WHAT[TRACKPAD_READINGS] = {
    "UP +  DOWN -   NOTCHES A TICK",
    "RIGHT +  LEFT -   NOTCHES A TICK",
    "SPREAD +  CLOSE -   LOG OF ZOOM A TICK",
};
static const float READING_RANGE[TRACKPAD_READINGS] = { 1.5f, 1.5f, 0.08f };

/* Colours: art direction, so they stay in code. */
static const Color READING_COLOR[TRACKPAD_READINGS] = {
    { 0.3f, 0.9f, 1.0f, 1.0f }, { 1.0f, 0.4f, 0.85f, 1.0f }, { 1.0f, 0.85f, 0.3f, 1.0f },
};
static const Color FRAME   = { 0.35f, 0.55f, 0.8f, 1.0f };
static const Color MINOR   = { 0.12f, 0.2f, 0.32f, 1.0f };
static const Color MAJOR   = { 0.22f, 0.4f, 0.62f, 1.0f };
static const Color MAP_AXIS = { 0.45f, 0.75f, 1.0f, 1.0f };
static const Color MARK    = { 0.45f, 1.0f, 0.55f, 1.0f };
static const Color TEXT    = { 0.75f, 0.85f, 0.95f, 1.0f };
static const Color DIM     = { 0.45f, 0.55f, 0.7f, 1.0f };

/* The map's landmarks: a place in map units, a size, a number of sides
 * (0: a ring) and a name. */
typedef struct Landmark {
    float x, y, size;
    int   sides;
    const char *name;
} Landmark;
static const Landmark LANDMARKS[] = {
    { 4.0f, -3.0f, 0.8f, 3, "TOWER" },    { -6.0f, 4.0f, 1.2f, 0, "LAKE" },
    { 9.0f, 8.0f, 1.0f, 6, "HIVE" },      { -9.0f, -8.0f, 1.4f, 4, "FORT" },
    { 2.0f, 7.0f, 0.9f, 5, "STAR" },      { -1.0f, -10.0f, 1.6f, 0, "CRATER" },
};
enum { LANDMARK_COUNT = sizeof LANDMARKS / sizeof LANDMARKS[0] };

/* The lamps' words, in binding order from INPUT_MOUSE_WHEEL_UP (the
 * first four under WHEEL, the last two under PINCH). */
static const char *const LAMP_NAME[TRACKPAD_LAMPS] = { "UP", "DOWN", "LEFT", "RIGHT", "OPEN", "CLOSE" };

void lab_trackpad_start(LabTrackpad *s, Uint64 seed)
{
    (void)seed;   /* nothing random here */
    s->zoom = s->prev_zoom = ZOOM_START;
}

/* Which bindings this tick's readings would press, as the engine decides
 * per event: the wheel the way it went furthest, the pinch by its sign. */
static void light_lamps(LabTrackpad *s, float wheel, float wheel_x, float pinch, float dt)
{
    for (int i = 0; i < TRACKPAD_LAMPS; i++) s->lamp[i] = SDL_max(0.0f, s->lamp[i] - dt / LAMP_TIME);
    int way = INPUT_MOUSE_NONE;
    if (wheel != 0.0f || wheel_x != 0.0f) {
        if (SDL_fabsf(wheel) >= SDL_fabsf(wheel_x)) way = wheel > 0.0f ? INPUT_MOUSE_WHEEL_UP : INPUT_MOUSE_WHEEL_DOWN;
        else                                        way = wheel_x > 0.0f ? INPUT_MOUSE_WHEEL_RIGHT : INPUT_MOUSE_WHEEL_LEFT;
    }
    if (way != INPUT_MOUSE_NONE) s->lamp[way - INPUT_MOUSE_WHEEL_UP] = 1.0f;
    if (pinch != 0.0f) s->lamp[(pinch > 0.0f ? INPUT_MOUSE_PINCH_OPEN : INPUT_MOUSE_PINCH_CLOSE) - INPUT_MOUSE_WHEEL_UP] = 1.0f;
}

void lab_trackpad_update(LabTrackpad *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_cam_x = s->cam_x;
    s->prev_cam_y = s->cam_y;
    s->prev_zoom = s->zoom;

    /* The readings, kept raw for the drawing. */
    const float read[TRACKPAD_READINGS] = { in->wheel, in->wheel_x, in->pinch };
    for (int i = 0; i < TRACKPAD_READINGS; i++) {
        s->now[i] = read[i];
        s->total[i] += read[i];
        s->history[i][s->head] = read[i];
    }
    s->head = (s->head + 1) % TRACKPAD_HISTORY;
    light_lamps(s, in->wheel, in->wheel_x, in->pinch, t->dt);

    if (input_pressed(in, ACTION_FIRE)) {   /* back to the start */
        s->cam_x = s->cam_y = 0.0f;
        s->zoom = ZOOM_START;
        s->resets++;
        lab_emit(t, EVT_LAB_PING, s->resets, (MAP_LEFT + MAP_RIGHT) * 0.5f);
        return;
    }
    /* Panning: the scroll moves the view as it moves a page (the engine
     * has undone "natural" scrolling, so with it on the map follows the
     * fingers). Screen units over the zoom: the same swipe moves the map
     * the same distance on the screen at every zoom. With ALT held the
     * wheel zooms instead (a mouse with no trackpad). */
    const bool alt = input_down(in, ACTION_ALT);
    s->cam_x += (in->wheel_x * PAN_PER_NOTCH + in->move_x * KEY_PAN * t->dt) / s->zoom;
    s->cam_y += ((alt ? 0.0f : -in->wheel * PAN_PER_NOTCH) + in->move_y * KEY_PAN * t->dt) / s->zoom;
    /* Zooming: logs add, so the pinch, the wheel and the keys simply sum. */
    const float zoom_log = in->pinch + (alt ? in->wheel * WHEEL_ZOOM : 0.0f) - in->axis[AXIS_LOOK_Y] * KEY_ZOOM * t->dt;
    s->zoom = clampf(s->zoom * SDL_expf(zoom_log), ZOOM_MIN, ZOOM_MAX);
}

/* ---- Drawing --------------------------------------------------------------- */

/* The grid's lines one way: every 'step' map units from 'from' to 'to'
 * (map units), at screen 'origin' + (m - cam) * zoom, across the panel. */
static void grid_lines(Renderer *r, bool vertical, float cam, float zoom, float step, Color color, float width)
{
    const float lo = vertical ? MAP_LEFT : MAP_TOP, hi = vertical ? MAP_RIGHT : MAP_BOTTOM;
    const float mid = (lo + hi) * 0.5f;
    const float first = SDL_ceilf((cam - (mid - lo) / zoom) / step) * step;
    const int most = (int)SDL_ceilf((hi - lo) / (step * zoom)) + 1;   /* lines across the panel: an int counter */
    for (int k = 0; k <= most; k++) {
        const float m = first + (float)k * step;
        const float at = (m - cam) * zoom + mid;
        if (at > hi) break;
        const Color c = SDL_fabsf(m) < step * 0.5f ? MAP_AXIS : color;   /* the map's own axes, brighter */
        if (vertical) neon_line(r, vec2(at, MAP_TOP), vec2(at, MAP_BOTTOM), width, c);
        else          neon_line(r, vec2(MAP_LEFT, at), vec2(MAP_RIGHT, at), width, c);
    }
}

/* One landmark wherever its tile repeats inside the panel: the copies from
 * the first tile left of (above) the panel to the last one right of
 * (below) it. Only what fits wholly inside is drawn: there is no clipping. */
static void draw_landmark(Renderer *r, const Landmark *l, float cam_x, float cam_y, float zoom, Vec2 mid)
{
    const float size = l->size * zoom;
    if (size < 3.0f) return;   /* too small to see */
    const float half_w = (MAP_RIGHT - MAP_LEFT) * 0.5f / zoom, half_h = (MAP_BOTTOM - MAP_TOP) * 0.5f / zoom;
    const int x0 = (int)SDL_floorf((cam_x - half_w - l->x) / TILE), x1 = (int)SDL_ceilf((cam_x + half_w - l->x) / TILE);
    const int y0 = (int)SDL_floorf((cam_y - half_h - l->y) / TILE), y1 = (int)SDL_ceilf((cam_y + half_h - l->y) / TILE);
    for (int ty = y0; ty <= y1; ty++) {
        for (int tx = x0; tx <= x1; tx++) {
            const Vec2 at = vec2(mid.x + (l->x + (float)tx * TILE - cam_x) * zoom, mid.y + (l->y + (float)ty * TILE - cam_y) * zoom);
            if (at.x - size < MAP_LEFT || at.x + size > MAP_RIGHT || at.y - size < MAP_TOP || at.y + size + SMALL_SIZE * 2.0f > MAP_BOTTOM - TEXT_SIZE - 20.0f) continue;   /* (the bottom: the middle's place) */
            if (l->sides == 0) neon_ring(r, at, size, 40, 2.5f, MARK);
            else               neon_ngon(r, at, size, l->sides, 0.0f, 2.5f, MARK);
            if (zoom >= LABEL_MIN_ZOOM) font_draw_text(r, l->name, vec2(at.x, at.y + size + 6.0f), SMALL_SIZE, FONT_ALIGN_CENTER, MARK);
        }
    }
}

static void draw_map(const LabTrackpad *s, Renderer *r, float alpha)
{
    const float cam_x = s->prev_cam_x + (s->cam_x - s->prev_cam_x) * alpha;
    const float cam_y = s->prev_cam_y + (s->cam_y - s->prev_cam_y) * alpha;
    /* The zoom blends as a log, so a fast pinch looks even. */
    const float zoom = SDL_expf(SDL_logf(s->prev_zoom) + (SDL_logf(s->zoom) - SDL_logf(s->prev_zoom)) * alpha);
    const Vec2 mid = vec2((MAP_LEFT + MAP_RIGHT) * 0.5f, (MAP_TOP + MAP_BOTTOM) * 0.5f);
    neon_panel(r, mid, vec2(MAP_RIGHT - MAP_LEFT, MAP_BOTTOM - MAP_TOP), FRAME, 0.6f);
    if (zoom >= MINOR_MIN_GAP) {
        grid_lines(r, true, cam_x, zoom, 1.0f, MINOR, 1.0f);
        grid_lines(r, false, cam_y, zoom, 1.0f, MINOR, 1.0f);
    }
    grid_lines(r, true, cam_x, zoom, 10.0f, MAJOR, 2.0f);
    grid_lines(r, false, cam_y, zoom, 10.0f, MAJOR, 2.0f);
    for (int i = 0; i < LANDMARK_COUNT; i++) draw_landmark(r, &LANDMARKS[i], cam_x, cam_y, zoom, mid);
    neon_ring(r, mid, 6.0f, 16, 2.0f, TEXT);   /* the view's middle */
    char text[96];
    snprintf(text, sizeof text, "MIDDLE  X %.1f  Y %.1f   ZOOM %.1f", (double)cam_x, (double)-cam_y, (double)zoom);
    font_draw_text(r, text, vec2(MAP_LEFT + 16.0f, MAP_BOTTOM - TEXT_SIZE - 14.0f), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT);
}

/* One reading: its name and value, a bar centred on 0, the trace of the
 * last two seconds under it (oldest on the left), and its total. */
static void draw_reading(const LabTrackpad *s, Renderer *r, int i)
{
    const float top = READ_TOP + READ_STEP * (float)i, mid_x = (READ_LEFT + READ_RIGHT) * 0.5f;
    const float half = (READ_RIGHT - READ_LEFT) * 0.5f, range = READING_RANGE[i];
    const Color c = READING_COLOR[i];
    char text[96];
    snprintf(text, sizeof text, "%s  %+.3f", READING_NAME[i], (double)s->now[i]);
    font_draw_text(r, text, vec2(READ_LEFT, top), TEXT_SIZE, FONT_ALIGN_LEFT, c);
    snprintf(text, sizeof text, "TOTAL %+.2f", (double)s->total[i]);
    font_draw_text(r, text, vec2(READ_RIGHT, top), TEXT_SIZE, FONT_ALIGN_RIGHT, DIM);
    font_draw_text(r, READING_WHAT[i], vec2(READ_LEFT, top + 30.0f), SMALL_SIZE, FONT_ALIGN_LEFT, DIM);

    /* The bar: from the middle, as far as this tick's value over the range. */
    const float bar_y = top + 52.0f + BAR_HEIGHT * 0.5f;
    neon_panel(r, vec2(mid_x, bar_y), vec2(half * 2.0f, BAR_HEIGHT), color_scale(c, 0.5f), 0.4f);
    const float reach = clampf(s->now[i] / range, -1.0f, 1.0f) * half;
    if (reach != 0.0f) renderer_rect(r, vec2(mid_x + reach * 0.5f, bar_y), SDL_fabsf(reach), BAR_HEIGHT - 8.0f, color_scale(c, 1.4f));
    neon_line(r, vec2(mid_x, bar_y - BAR_HEIGHT * 0.5f), vec2(mid_x, bar_y + BAR_HEIGHT * 0.5f), 2.0f, TEXT);

    /* The trace: one point a tick, oldest first (the ring starts at 'head'). */
    const float trace_mid = bar_y + BAR_HEIGHT * 0.5f + 12.0f + TRACE_HEIGHT * 0.5f;
    neon_line(r, vec2(READ_LEFT, trace_mid), vec2(READ_RIGHT, trace_mid), 1.0f, color_scale(c, 0.3f));
    Vec2 prev = vec2(0.0f, 0.0f);
    for (int k = 0; k < TRACKPAD_HISTORY; k++) {
        const float v = s->history[i][(s->head + k) % TRACKPAD_HISTORY];
        const Vec2 p = vec2(READ_LEFT + (READ_RIGHT - READ_LEFT) * (float)k / (float)(TRACKPAD_HISTORY - 1),
                            trace_mid - clampf(v / range, -1.0f, 1.0f) * TRACE_HEIGHT * 0.5f);
        if (k > 0) neon_line(r, prev, p, 2.0f, c);
        prev = p;
    }
}

/* The six bindings in a row: lit on the ticks their gesture would press them. */
static void draw_lamps(const LabTrackpad *s, Renderer *r)
{
    font_draw_text(r, "WOULD PRESS THE BINDING", vec2(READ_LEFT, LAMP_Y - 78.0f), SMALL_SIZE, FONT_ALIGN_LEFT, DIM);
    font_draw_text(r, "WHEEL", vec2(READ_LEFT + (READ_RIGHT - READ_LEFT) * 2.0f / 6.0f, LAMP_Y - 50.0f), SMALL_SIZE, FONT_ALIGN_CENTER, READING_COLOR[TRACKPAD_WHEEL_Y]);
    font_draw_text(r, "PINCH", vec2(READ_LEFT + (READ_RIGHT - READ_LEFT) * 5.0f / 6.0f, LAMP_Y - 50.0f), SMALL_SIZE, FONT_ALIGN_CENTER, READING_COLOR[TRACKPAD_PINCH]);
    const float gap = (READ_RIGHT - READ_LEFT) / (float)TRACKPAD_LAMPS;
    for (int i = 0; i < TRACKPAD_LAMPS; i++) {
        const Vec2 at = vec2(READ_LEFT + gap * ((float)i + 0.5f), LAMP_Y);
        const Color c = READING_COLOR[i < 2 ? TRACKPAD_WHEEL_Y : i < 4 ? TRACKPAD_WHEEL_X : TRACKPAD_PINCH];
        neon_ring(r, at, 14.0f, 20, 2.0f, color_scale(c, 0.35f + s->lamp[i]));
        if (s->lamp[i] > 0.0f) renderer_glow(r, at, 34.0f * s->lamp[i], color_scale(c, s->lamp[i]));
        font_draw_text(r, LAMP_NAME[i], vec2(at.x, at.y + 24.0f), SMALL_SIZE, FONT_ALIGN_CENTER, s->lamp[i] > 0.0f ? c : DIM);
    }
}

void lab_trackpad_draw(const LabTrackpad *s, Renderer *r, float alpha, float time)
{
    (void)time;
    draw_map(s, r, alpha);
    for (int i = 0; i < TRACKPAD_READINGS; i++) draw_reading(s, r, i);
    draw_lamps(s, r);
    const float cx = (float)GAME_WIDTH * 0.5f;
    font_draw_text(r, "TWO FINGERS: PAN   PINCH: ZOOM   ALT + WHEEL: ZOOM", vec2(cx, HELP_Y), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);
    font_draw_text(r, "WASD: PAN   UP / DOWN: ZOOM   FIRE: BACK TO THE START", vec2(cx, HELP_Y + 32.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);
#if INPUT_HAS_PINCH
    font_draw_text(r, "PINCH NEEDS A TRACKPAD AND SDL 3.4: THIS BUILD READS IT", vec2(cx, HELP_Y + 66.0f), SMALL_SIZE, FONT_ALIGN_CENTER, DIM);
#else
    font_draw_text(r, "THIS BUILD HAS AN SDL OLDER THAN 3.4: NO PINCH EVENTS  PINCH STAYS 0", vec2(cx, HELP_Y + 66.0f), SMALL_SIZE, FONT_ALIGN_CENTER, DIM);
#endif
}

/* The bot's script, a phase every 90 ticks, as a trackpad would give it:
 * small fractions every tick, swelling and easing. */
void lab_trackpad_bot(const LabTrackpad *s, Input *in, Uint64 tick)
{
    (void)s;
    const int phase = (int)((tick / 90) % 7);
    const float swell = 0.6f + 0.4f * SDL_sinf((float)(tick % 90) * 0.21f);   /* never quite even */
    switch (phase) {
    case 0: in->wheel_x = 0.3f * swell;  break;                               /* swipe right */
    case 1: in->wheel = -0.3f * swell; break;                                 /* swipe down */
    case 2: in->pinch = 0.008f * swell; break;                                /* spread: zoom in */
    case 3: in->wheel_x = -0.3f * swell; in->wheel = 0.12f * swell; break;   /* left and a little up */
    case 4: in->pinch = -0.016f * swell; break;                               /* close: zoom out */
    case 5: in->down[ACTION_ALT] = true; in->wheel = (tick % 20) < 2 ? 1.0f : 0.0f; break;   /* ALT + wheel notches */
    default: in->down[ACTION_FIRE] = (tick % 90) == 80; break;                /* back to the start */
    }
}
