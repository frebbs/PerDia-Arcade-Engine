/* =============================================================================
 * game/lab_launch_lines.c: the LAUNCH LINES lab (see lab_launch_lines.h)
 *
 * The rules only choose a source; the drawing builds that source's lines
 * with states/launch_lines.h every frame (launch_lines_for for the labs'
 * own, launch_lines_from for a hook, launch_lines_stats for the default) and
 * lays them out as the launch screen's craft preview does: the badge, the
 * name, the line about it, then one line of numbers under another.
 * ============================================================================= */

#include "game/lab_launch_lines.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"          /* GAME_WIDTH */
#include "core/tuning.h"          /* tune.player_shots: the default line's shots */
#include "game/ship.h"            /* the bench: its name, words and badge */
#include "render/font.h"
#include "render/neon.h"
#include "states/launch_lines.h"

/* The sources of lines, in the order FIRE steps through them. */
enum {
    LAUNCH_SOURCE_BENCH,     /* the labs' own hook */
    LAUNCH_SOURCE_HERO,      /* a sample hook of a game without shots */
    LAUNCH_SOURCE_DEFAULT,   /* no hook: the engine's line */
    LAUNCH_SOURCE_NONE,      /* a hook that answers 0 */
    LAUNCH_SOURCE_COUNT
};

/* The lab's numbers: screen units and seconds. */
static const float FLASH_TIME   = 0.4f;
static const float LIST_X       = 150.0f;    /* the sources' left edge */
static const float LIST_Y       = 300.0f;    /* the first source's top */
static const float LIST_STEP    = 120.0f;    /* from one source to the next */
static const float LIST_SIZE    = 30.0f;
static const float NOTE_SIZE    = 17.0f;
static const float PANEL_X      = 1420.0f;   /* the craft panel's middle */
static const float PANEL_Y      = 560.0f;
static const float PANEL_W      = 840.0f;
static const float PANEL_H      = 640.0f;
static const float BADGE_Y      = 380.0f;    /* the badge's middle */
static const float BADGE_SIZE   = 170.0f;
static const float TEXT_SIZE    = 26.0f;     /* as tune.launch_ship_text_size: the lines' size */
static const float LINE_WIDTH   = 3.0f;
static const float HELP_Y       = 940.0f;
static const float HELP_SIZE    = 22.0f;

static const Color LIST_ON  = { 0.3f, 0.95f, 1.0f, 1.0f };
static const Color LIST_OFF = { 0.4f, 0.5f, 0.65f, 1.0f };
static const Color NOTE     = { 0.55f, 0.7f, 0.85f, 1.0f };
static const Color HERO     = { 1.0f, 0.75f, 0.3f, 1.0f };
static const Color LINES    = { 0.85f, 0.9f, 1.0f, 1.0f };

/* Each source's name in the list and a note on where its lines come from. */
static const char *const SOURCE_NAME[LAUNCH_SOURCE_COUNT] = { "THE BENCH", "A HERO", "NO HOOK", "NONE" };
static const char *const SOURCE_NOTE[LAUNCH_SOURCE_COUNT] = {
    "THE LABS OWN HOOK: THEIR LAUNCH SCREEN",
    "A SAMPLE HOOK: A GAME WITHOUT SHOTS",
    "THE ENGINE DEFAULT: SHOT STATS",
    "A HOOK THAT ANSWERS 0 LINES",
};

/* A sample hook, as a story game might name in its game/game_info.h: no
 * shots, its own numbers, a line of where the hero starts. */
static int hero_lines(int ship, char lines[][LAUNCH_LINE_LEN], int max)
{
    int n = 0;
    if (n < max) SDL_snprintf(lines[n++], LAUNCH_LINE_LEN, "COURAGE %d   WITS %d   LUCK %d", 3 + ship, 5, 2);
    if (n < max) SDL_snprintf(lines[n++], LAUNCH_LINE_LEN, "KNOWS 2 SPELLS");
    if (n < max) SDL_snprintf(lines[n++], LAUNCH_LINE_LEN, "STARTS IN THE OLD MILL");
    return n;
}

/* A hook that wants no lines at all. */
static int no_lines(int ship, char lines[][LAUNCH_LINE_LEN], int max)
{
    (void)ship;
    (void)lines;
    (void)max;
    return 0;
}

void lab_launch_lines_start(LabLaunchLines *s, Uint64 seed)
{
    (void)seed;   /* no randomness */
    s->source = LAUNCH_SOURCE_BENCH;
}

void lab_launch_lines_update(LabLaunchLines *s, const LabTick *t)
{
    s->flash = SDL_max(0.0f, s->flash - t->dt / FLASH_TIME);
    int step = 0;
    if (input_pressed(t->in, ACTION_FIRE)) step = 1;
    if (input_pressed(t->in, ACTION_ALT)) step = -1;
    if (step == 0) return;
    s->source = (s->source + step + LAUNCH_SOURCE_COUNT) % LAUNCH_SOURCE_COUNT;
    s->switches++;
    s->flash = 1.0f;
    lab_emit(t, EVT_LAB_PING, s->source, PANEL_X);
}

/* The chosen source's lines, built as the launch screen builds them. */
static int source_lines(int source, char lines[][LAUNCH_LINE_LEN])
{
    switch (source) {
    case LAUNCH_SOURCE_BENCH:   return launch_lines_for(SHIP_BALANCED, lines, LAUNCH_LINES_MAX);
    case LAUNCH_SOURCE_HERO:    return launch_lines_from(hero_lines, 0, lines, LAUNCH_LINES_MAX);
    case LAUNCH_SOURCE_DEFAULT: return launch_lines_stats(lines, LAUNCH_LINES_MAX, 1.0f, 1.0f, tune.player_shots);
    default:                    return launch_lines_from(no_lines, 0, lines, LAUNCH_LINES_MAX);
    }
}

/* The list of sources on the left, the chosen one bright with its note. */
static void draw_list(const LabLaunchLines *s, Renderer *r)
{
    for (int i = 0; i < LAUNCH_SOURCE_COUNT; i++) {
        const bool on = i == s->source;
        const float y = LIST_Y + LIST_STEP * (float)i;
        const Color c = on ? color_scale(LIST_ON, 1.0f + 0.6f * s->flash) : LIST_OFF;
        font_draw_text(r, SOURCE_NAME[i], vec2(LIST_X, y), LIST_SIZE, FONT_ALIGN_LEFT, c);
        font_draw_text(r, SOURCE_NOTE[i], vec2(LIST_X, y + LIST_SIZE * 1.5f), NOTE_SIZE, FONT_ALIGN_LEFT, on ? NOTE : LIST_OFF);
        if (on) neon_line(r, vec2(LIST_X - 40.0f, y), vec2(LIST_X - 40.0f, y + LIST_SIZE * 1.5f + NOTE_SIZE), LINE_WIDTH, c);
    }
}

/* The panel: laid out as the launch screen's craft preview (states/launch.c). */
static void draw_panel(const LabLaunchLines *s, Renderer *r)
{
    const ShipDef *bench = ship_def(SHIP_BALANCED);
    const bool hero = s->source == LAUNCH_SOURCE_HERO;
    const Color c = hero ? HERO : bench->color;
    neon_panel(r, vec2(PANEL_X, PANEL_Y), vec2(PANEL_W, PANEL_H), color_scale(c, 0.5f + 0.5f * s->flash), 0.35f);
    if (hero) {
        neon_ngon(r, vec2(PANEL_X, BADGE_Y), BADGE_SIZE * 0.45f, 3, 0.0f, LINE_WIDTH, c);   /* a stand-in badge */
    } else {
        ship_draw(r, NULL, SHIP_BALANCED, vec2(PANEL_X, BADGE_Y), BADGE_SIZE, 0.0f, 1.0f);   /* NULL art: the vector badge */
    }
    const float line = TEXT_SIZE * 1.9f;   /* the launch screen's spacing */
    float below = BADGE_Y + BADGE_SIZE * 0.75f;
    font_draw_text(r, hero ? "THE WANDERER" : bench->name, vec2(PANEL_X, below), TEXT_SIZE * 1.8f, FONT_ALIGN_CENTER, c);
    below += TEXT_SIZE * 1.8f + line * 0.6f;
    font_draw_text(r, hero ? "A HERO OF A STORY GAME" : bench->about, vec2(PANEL_X, below), TEXT_SIZE, FONT_ALIGN_CENTER, NOTE);

    char lines[LAUNCH_LINES_MAX][LAUNCH_LINE_LEN];
    const int count = source_lines(s->source, lines);
    for (int i = 0; i < count; i++) {
        const float size = font_fit_size(lines[i], TEXT_SIZE, PANEL_W - 60.0f);
        font_draw_text(r, lines[i], vec2(PANEL_X, below + line * (float)(i + 1)), size, FONT_ALIGN_CENTER, LINES);
    }
    char text[48];
    snprintf(text, sizeof text, "%d LINE%s", count, count == 1 ? "" : "S");
    font_draw_text(r, text, vec2(PANEL_X + PANEL_W * 0.5f - 30.0f, PANEL_Y + PANEL_H * 0.5f - 50.0f), NOTE_SIZE,
                   FONT_ALIGN_RIGHT, LIST_OFF);
}

void lab_launch_lines_draw(const LabLaunchLines *s, Renderer *r, float alpha, float time)
{
    (void)alpha;   /* nothing moves between ticks */
    (void)time;
    draw_list(s, r);
    draw_panel(s, r);
    font_draw_text(r, "FIRE: THE NEXT SOURCE   ALT: THE ONE BEFORE", vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, NOTE);
}

void lab_launch_lines_bot(const LabLaunchLines *s, Input *in, Uint64 tick)
{
    (void)s;
    in->down[ACTION_FIRE] = (tick % 90) < 3;                 /* the next source every second and a half */
    in->down[ACTION_ALT] = (tick % 400) >= 200 && (tick % 400) < 203;   /* and back one now and then */
}
