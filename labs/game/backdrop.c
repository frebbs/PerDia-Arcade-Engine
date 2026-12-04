/* =============================================================================
 * game/backdrop.c: a grid and turning squares behind the menus (see backdrop.h)
 * ============================================================================= */

#include "game/backdrop.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "render/neon.h"

static const Color GRID   = { 0.15f, 0.45f, 0.9f, 1.0f };
static const Color SQUARE = { 1.0f, 0.3f, 0.85f, 1.0f };

void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights)
{
    (void)art;
    (void)lights;
    const float t = ((float)tick + alpha) * GAME_TICK_DT;   /* seconds, between ticks */
    const float step = 120.0f, w = (float)GAME_WIDTH, h = (float)GAME_HEIGHT;
    const Color grid = color_scale(GRID, 0.25f * strength);
    const float drift = SDL_fmodf(t * 8.0f, step);   /* the upright lines slide slowly right */
    for (int i = 0; (float)i * step < w; i++) {
        const float x = drift + (float)i * step;
        renderer_line(r, vec2(x, 0.0f), vec2(x, h), 1.0f, grid);
    }
    for (int i = 0; (float)i * step < h; i++) renderer_line(r, vec2(0.0f, (float)i * step), vec2(w, (float)i * step), 1.0f, grid);
    /* Five squares across the screen, each turning at its own speed. */
    for (int i = 0; i < 5; i++) {
        const float x = w * (0.1f + 0.2f * (float)i), y = h * (0.3f + 0.4f * (float)(i % 2));
        neon_ngon(r, vec2(x, y), 60.0f + 20.0f * (float)(i % 3), 4, t * (0.2f + 0.1f * (float)i), 2.0f,
                  color_scale(SQUARE, 0.35f * strength));
    }
}

void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha)
{
    (void)r; (void)art; (void)tick; (void)alpha;
}
