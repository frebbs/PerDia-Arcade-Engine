/* =============================================================================
 * game/lab_bake_text.c: the BAKE TEXT lab (see lab_bake_text.h)
 *
 * "baked/lab_bake_text.h" is not in the source tree: the build writes it
 * (and its .c) into <build>/labs/generated/baked/ from
 * labs/data/bake_lab.txt, because labs/game.cmake lists that file in
 * PERDIA_GAME_BAKE_TEXT. 'lab_bake_text' is then an ordinary array of the
 * program's, 'const char lab_bake_text[]', ending in a '\0'.
 *
 * The vector font (render/font.h) draws every printable ASCII character,
 * quotes, backslash and brackets included, so the text reads as it is.
 * ============================================================================= */

#include "game/lab_bake_text.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "baked/lab_bake_text.h"   /* lab_bake_text, lab_bake_text_size: written by the build */
#include "core/config.h"         /* GAME_WIDTH */
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: screen units, lines and seconds. */
static const float TEXT_X      = 180.0f;   /* the text's left edge */
static const float TEXT_Y      = 170.0f;   /* the first line's top */
static const float TEXT_SIZE   = 24.0f;    /* a letter's height; a character is as wide (the font's advance) */
static const float LINE_STEP   = 40.0f;    /* from one line's top to the next */
static const int   VIEW_LINES  = 16;       /* lines in the window */
static const int   PAGE_LINES  = 8;        /* lines a FIRE or an ALT scrolls */
static const float GLIDE_RATE  = 8.0f;     /* how fast the view follows: the share of the gap closed a second */
static const float FRAME_PAD   = 24.0f;    /* the frame round the window, outside the text */
static const float INFO_Y      = 880.0f;   /* the numbers' line */
static const float HELP_Y      = 940.0f;   /* the help line */
static const float INFO_SIZE   = 24.0f;
static const int   BOT_EVERY   = 120;      /* ticks between the bot's taps of FIRE */

static const Color TEXT  = { 0.55f, 0.95f, 1.0f, 1.0f };
static const Color FRAME = { 0.25f, 0.4f, 0.6f, 1.0f };
static const Color INFO  = { 1.0f, 0.85f, 0.4f, 1.0f };
static const Color HELP  = { 0.55f, 0.7f, 0.85f, 1.0f };

Uint32 lab_bake_text_checksum(const char *bytes, size_t size)
{
    Uint32 h = 2166136261u;   /* FNV-1a: start from the offset basis, then for each byte xor and multiply */
    for (size_t i = 0; i < size; i++) {
        h ^= (Uint32)(unsigned char)bytes[i];   /* through unsigned char: a 'char' of 0x80 or more may be negative */
        h *= 16777619u;
    }
    return h;
}

void lab_bake_text_start(LabBakeText *s, Uint64 seed)
{
    (void)seed;   /* nothing random: the text is the program's own */
    s->size = (int)lab_bake_text_size;
    s->checksum = lab_bake_text_checksum(lab_bake_text, lab_bake_text_size);
    /* The lines: one starts at 0 and after every '\n' that is not the last byte. */
    s->lines = 0;
    s->shown = 0;
    for (int i = 0; i < s->size; i++) {
        if (i == 0 || lab_bake_text[i - 1] == '\n') {
            if (s->shown < LAB_BAKE_MAX_LINES) s->line_start[s->shown++] = i;
            s->lines++;
        }
    }
}

/* The last line 'top' may be: the window's last line is the text's. */
static int last_top(const LabBakeText *s)
{
    return SDL_max(0, s->shown - VIEW_LINES);
}

void lab_bake_text_update(LabBakeText *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_scroll = s->scroll;
    if (input_pressed(in, ACTION_FIRE)) {
        s->top = (s->top >= last_top(s)) ? 0 : SDL_min(s->top + PAGE_LINES, last_top(s));   /* after the end: the top */
        s->pages++;
        lab_emit(t, EVT_LAB_PING, s->top, TEXT_X);
    }
    if (input_pressed(in, ACTION_ALT)) {
        s->top = SDL_max(0, s->top - PAGE_LINES);
        s->pages++;
        lab_emit(t, EVT_LAB_PING, s->top, TEXT_X);
    }
    /* The wheel: a notch up (positive) shows the line above. */
    if (in->wheel != 0.0f) s->top = SDL_clamp(s->top - (in->wheel > 0.0f ? 1 : -1), 0, last_top(s));
    /* The view glides to 'top', closing GLIDE_RATE of the gap a second. */
    s->scroll += ((float)s->top - s->scroll) * SDL_min(1.0f, GLIDE_RATE * t->dt);
}

/* Draws line 'n' of the text with its top at 'y', 'fade' 0..1 bright. */
static void draw_line(const LabBakeText *s, Renderer *r, int n, float y, float fade)
{
    char line[128];   /* one line, cut at the window's width; a '\0' added */
    int len = 0;
    for (int i = s->line_start[n]; i < s->size && lab_bake_text[i] != '\n' && len < (int)sizeof line - 1; i++) {
        const char ch = lab_bake_text[i];
        line[len++] = (ch == '\t' || ch == '\r') ? ' ' : ch;
    }
    line[len] = '\0';
    font_draw_text(r, line, vec2(TEXT_X, y), TEXT_SIZE, FONT_ALIGN_LEFT, color_scale(TEXT, fade));
}

void lab_bake_text_draw(const LabBakeText *s, Renderer *r, float alpha, float time)
{
    (void)time;
    const float scroll = s->prev_scroll + (s->scroll - s->prev_scroll) * alpha;
    const float bottom = TEXT_Y + (float)VIEW_LINES * LINE_STEP;
    /* The window's frame: FRAME_PAD round the text (the last line's letters end TEXT_SIZE below its top). */
    const float frame_top = TEXT_Y - FRAME_PAD;
    const float frame_bottom = bottom - LINE_STEP + TEXT_SIZE + FRAME_PAD;
    neon_panel(r, vec2((float)GAME_WIDTH * 0.5f, (frame_top + frame_bottom) * 0.5f),
               vec2((float)GAME_WIDTH - 2.0f * (TEXT_X - FRAME_PAD), frame_bottom - frame_top), FRAME, 0.15f);
    /* The lines in the window; one half in view at an edge is dimmed. */
    const int first = (int)SDL_floorf(scroll);
    for (int n = SDL_max(0, first); n < s->shown && n <= first + VIEW_LINES; n++) {
        const float y = TEXT_Y + ((float)n - scroll) * LINE_STEP;
        const float fade = SDL_clamp(SDL_min(y - TEXT_Y, bottom - LINE_STEP - y) / LINE_STEP + 1.0f, 0.0f, 1.0f);
        if (fade > 0.0f) draw_line(s, r, n, y, fade);
    }
    char text[128];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "BAKED: %d BYTES  %d LINES  CHECKSUM %08X  LINE %d", s->size, s->lines,
             (unsigned)s->checksum, s->top + 1);
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, INFO_Y), INFO_SIZE, FONT_ALIGN_CENTER, INFO);
    font_draw_text(r, "FIRE: SCROLL ON   ALT: BACK   WHEEL: A LINE", vec2((float)GAME_WIDTH * 0.5f, HELP_Y),
                   INFO_SIZE, FONT_ALIGN_CENTER, HELP);
}

void lab_bake_text_bot(const LabBakeText *s, Input *in, Uint64 tick)
{
    (void)s;
    in->down[ACTION_FIRE] = (tick % (Uint64)BOT_EVERY) < 3;   /* a short tap every two seconds */
}
