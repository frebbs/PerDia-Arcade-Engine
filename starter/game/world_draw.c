/* =============================================================================
 * game/world_draw.c: drawing the field, the player and the HUD; the backdrop
 *
 * The player's shape is a picture made of parts (render/shape.h): a table of
 * lines, boxes and rings in the shape's own units, drawn at any size by
 * shape_draw (player_draw; the launch screen draws it too, game/ship.c).
 *
 * Drawing only READS the World ('const World *'): nothing here can change
 * the game, so a frame may be drawn any number of times between two ticks.
 * 'alpha' (0..1) says how far the frame is between the last tick and the
 * next: what moves is drawn at vec2_lerp(prev_pos, pos, alpha), so motion
 * is smooth at any frame rate. The screen is GAME_WIDTH x GAME_HEIGHT units
 * whatever the window's size.
 * ============================================================================= */

#include "game/world.h"

#include "core/config.h"
#include "core/tuning.h"
#include "game/backdrop.h"
#include "render/backdrop_lights.h"
#include "render/neon.h"    /* color_with_alpha */
#include "render/shape.h"
#include "ui/hud.h"   /* hud_text: words at the screen's corners */

static const Color EDGE = { 0.35f, 0.5f, 1.0f, 1.0f };
static const Color DEV  = { 1.0f, 0.55f, 0.1f, 1.0f };

/* A macro, not a 'static const Color': a static table's initializer must be a
 * constant expression, and C does not count a const variable as one (GCC
 * accepts it as an extension, Clang does not). */
#define DARK      { 0.02f, 0.06f, 0.1f, 1.0f }
#define BODY_RGBA { 0.3f, 0.95f, 1.0f, 1.0f }
static const Color BODY = BODY_RGBA;   /* the same colour, as a value to pass around */

/* The player's look. Units: the body's radius is 1, the origin its middle,
 * +y down like the screen. */
static const ShapePart PLAYER_PARTS[] = {
    { SHAPE_FILL, -0.7f, -0.7f, 0.7f, 0.7f, DARK },        /* dark under the outline: it hides what is behind */
    { SHAPE_RING,  0.0f,  0.0f, 1.0f, 0.0f, BODY_RGBA },
    { SHAPE_BOX,  -0.35f, -0.35f, 0.35f, 0.35f, BODY_RGBA },
};
static const Shape PLAYER_SHAPE = { PLAYER_PARTS, (int)(sizeof PLAYER_PARTS / sizeof PLAYER_PARTS[0]) };

void player_draw(Renderer *r, Vec2 pos, float scale, float lit)
{
    const float radius = tune.player_size * 0.5f * scale;
    shape_draw(r, &PLAYER_SHAPE, pos, radius, lit, tune.vector_line_width);
    renderer_glow(r, pos, radius * 1.2f, color_with_alpha(BODY, 0.2f * lit));
}

void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha)
{
    (void)r; (void)art; (void)tick; (void)alpha;   /* nothing under the lights */
}

void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights)
{
    /* The engine's drifting lights (render/backdrop_lights.h) in their default
     * style: a small struct returned BY VALUE (a copy), nothing to keep or free. */
    const BackdropLights style = backdrop_lights_default();
    backdrop_lights_draw(r, art, tick, alpha, strength, lights, &style);
}

/* The field's edge: four lines, tune.field_margin in from the screen's. */
static void draw_field(Renderer *r)
{
    const float m = tune.field_margin, w = (float)GAME_WIDTH - m, h = (float)GAME_HEIGHT - m;
    const float line = tune.vector_line_width;
    renderer_line(r, vec2(m, m), vec2(w, m), line, EDGE);
    renderer_line(r, vec2(w, m), vec2(w, h), line, EDGE);
    renderer_line(r, vec2(w, h), vec2(m, h), line, EDGE);
    renderer_line(r, vec2(m, h), vec2(m, m), line, EDGE);
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    backdrop_draw(r, art, ui_tick, alpha, tune.backdrop_field_strength, NULL);
    draw_field(r);
    player_draw(r, vec2_lerp(w->player.prev_pos, w->player.pos, alpha), 1.0f, 1.0f);
    if (w->cheated && !w->demo) {
        hud_text(r, HUD_BOTTOM_LEFT, tune.hud_margin, tune.hud_margin, 0, "DEV", tune.hud_text_size * 0.7f, DEV);
    }
}
