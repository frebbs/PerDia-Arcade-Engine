/* =============================================================================
 * game/scenery.c: the sky, the far hills, the trees and the undergrowth
 * (see scenery.h)
 *
 * Shapes and colours are art direction, so they stay in code (the tuning
 * file holds the numbers of the RULES). Sizes hang on tune.tree_size, the
 * one number that says how big a tree's unit is.
 *
 * Filled shapes are drawn DARK with a bright outline: the dark fill hides
 * what is behind (a far hill, another tree), the outline is what glows.
 * Outlines use renderer_line, not neon_line: the bloom gives the glow, and
 * a forest of neon lines would use up the frame's vertices (renderer_stats).
 * ============================================================================= */

#include "game/scenery.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "render/neon.h"       /* color_with_alpha */
#include "render/parallax.h"

/* Each kind of thing has its own stretch of the world per slot, and its own
 * stream of hash numbers so a tree and a rock in slot 7 are unrelated. */
enum { STREAM_TREE = 500, STREAM_GRASS = 600, STREAM_BUSH = 700, STREAM_ROCK = 800 };
static const float TREE_SLOT = 150.0f, GRASS_SLOT = 24.0f, BUSH_SLOT = 190.0f, ROCK_SLOT = 260.0f;

static const Color SKY_TOP     = { 0.010f, 0.012f, 0.050f, 1.0f };
static const Color SKY_MID     = { 0.045f, 0.025f, 0.120f, 1.0f };
static const Color SKY_LOW     = { 0.200f, 0.060f, 0.220f, 1.0f };
static const Color PLANET_FILL = { 0.060f, 0.050f, 0.140f, 1.0f };
static const Color PLANET_RIM  = { 0.75f, 0.60f, 1.0f, 0.9f };
static const Color RING_COLOR  = { 1.0f, 0.55f, 0.85f, 0.75f };
static const Color DARK_LEAF   = { 0.012f, 0.070f, 0.060f, 1.0f };
static const Color PINE_LINE   = { 0.30f, 1.0f, 0.60f, 0.85f };
static const Color LEAF_LINE   = { 0.35f, 0.90f, 0.95f, 0.80f };
static const Color TRUNK_LINE  = { 0.85f, 0.60f, 0.35f, 0.80f };
static const Color BARE_LINE   = { 0.85f, 0.45f, 1.0f, 0.75f };
static const Color GRASS_LINE  = { 0.35f, 1.0f, 0.60f, 0.70f };
static const Color ROCK_FILL   = { 0.030f, 0.040f, 0.070f, 1.0f };
static const Color ROCK_LINE   = { 0.55f, 0.65f, 0.90f, 0.70f };

/* The slot's hash number 'k' in its stream: 0 .. just under 1. A slot left
 * of the world's start has a negative number; going through Sint32 keeps
 * the conversion to unsigned well defined. */
static float pick(long slot, Uint32 stream, Uint32 k)
{
    return parallax_hash01((Uint32)(Sint32)slot, stream + k);
}

/* ---- Small drawing helpers --------------------------------------------------- */

enum { DISC_POINTS = 14 };

/* A filled circle: a fan of thin triangles round the centre (more of them
 * for a big one). */
static void disc(Renderer *r, Vec2 c, float radius, Color color)
{
    const int points = radius > 80.0f ? 48 : DISC_POINTS;
    for (int i = 0; i < points; i++) {
        const float a0 = (float)i * (2.0f * SDL_PI_F / (float)points), a1 = (float)(i + 1) * (2.0f * SDL_PI_F / (float)points);
        renderer_triangle(r, c, vec2(c.x + SDL_cosf(a0) * radius, c.y + SDL_sinf(a0) * radius),
                          vec2(c.x + SDL_cosf(a1) * radius, c.y + SDL_sinf(a1) * radius), color);
    }
}

/* A circle's outline, squashed to an ellipse by 'flat' (1 = round) and
 * limited to the part from angle 'from' to 'to' (radians). */
static void arc(Renderer *r, Vec2 c, float radius, float flat, float from, float to, float width, Color color)
{
    /* More points for a bigger curve, so a planet's edge looks round and a
     * bush does not cost what a planet does. */
    const int points = SDL_clamp((int)(radius * SDL_fabsf(to - from) / 9.0f), 4, 64);
    Vec2 prev = vec2(c.x + SDL_cosf(from) * radius, c.y + SDL_sinf(from) * radius * flat);
    for (int i = 1; i <= points; i++) {
        const float a = from + (to - from) * (float)i / (float)points;
        const Vec2 p = vec2(c.x + SDL_cosf(a) * radius, c.y + SDL_sinf(a) * radius * flat);
        renderer_line(r, prev, p, width, color);
        prev = p;
    }
}

/* A clump of overlapping circles with ONE outline round the lot: every
 * circle's outline is drawn first, then every fill a little smaller, so
 * the fills cover the pieces of outline that fall inside the clump. */
static void clump(Renderer *r, const Vec2 *centres, const float *radii, int count, float width, Color fill, Color line)
{
    for (int i = 0; i < count; i++) arc(r, centres[i], radii[i], 1.0f, 0.0f, 2.0f * SDL_PI_F, width, line);
    for (int i = 0; i < count; i++) disc(r, centres[i], radii[i] - width * 0.5f, fill);
    /* A short dim curve inside each: the light catching the top of it. */
    for (int i = 0; i < count; i++) arc(r, centres[i], radii[i] * 0.62f, 1.0f, SDL_PI_F * 1.1f, SDL_PI_F * 1.6f, width * 0.7f, color_with_alpha(line, line.a * 0.35f));
}

/* ---- 1. The sky ---------------------------------------------------------------- */

void scenery_draw_sky(Renderer *r, float time)
{
    const float w = (float)GAME_WIDTH, h = (float)GAME_HEIGHT, mid = h * 0.55f;
    /* Two bands, each blending from its top colour to its bottom one: the
     * four colours are the rectangle's corners (top left, top right,
     * bottom right, bottom left). */
    const Color upper[4] = { SKY_TOP, SKY_TOP, SKY_MID, SKY_MID }, lower[4] = { SKY_MID, SKY_MID, SKY_LOW, SKY_LOW };
    renderer_rect_gradient(r, vec2(0.0f, 0.0f), vec2(w, mid), upper);
    renderer_rect_gradient(r, vec2(0.0f, mid), vec2(w, h), lower);

    /* A ringed planet. The ring's far half goes behind the disc, its near
     * half in front; a slow shimmer runs along it. */
    const Vec2 c = vec2(w * 0.77f, h * 0.26f);
    const float radius = 130.0f, ring = radius * 1.75f, flat = 0.22f;
    const Color shimmer = color_scale(RING_COLOR, 0.85f + 0.15f * SDL_sinf(time * 0.6f));
    renderer_glow(r, c, radius * 2.6f, color_with_alpha(PLANET_RIM, 0.10f));
    arc(r, c, ring, flat, SDL_PI_F, 2.0f * SDL_PI_F, 3.0f, color_with_alpha(shimmer, 0.35f));
    disc(r, c, radius, PLANET_FILL);
    for (int band = -2; band <= 2; band++) {   /* cloud bands: chords across the disc */
        const float y = (float)band * radius * 0.3f, half = SDL_sqrtf(radius * radius - y * y);
        renderer_line(r, vec2(c.x - half, c.y + y), vec2(c.x + half, c.y + y), 2.0f, color_with_alpha(PLANET_RIM, 0.14f));
    }
    arc(r, c, radius, 1.0f, 0.0f, 2.0f * SDL_PI_F, 3.0f, PLANET_RIM);
    arc(r, c, ring, flat, 0.0f, SDL_PI_F, 3.5f, shimmer);
    arc(r, c, ring * 0.86f, flat, 0.0f, SDL_PI_F, 2.0f, color_with_alpha(shimmer, 0.5f));
}

/* ---- 2. The far hills ---------------------------------------------------------- */

void scenery_draw_ridges(Renderer *r, float camera_x)
{
    const float bottom = (float)GAME_HEIGHT;
    /* Far to near: slower, paler and sharper the farther away. */
    static const ParallaxRidge RIDGES[] = {
        { .seed = 11, .factor = 0.05f, .base_y = 840.0f, .height = 420.0f, .wavelength = 520.0f, .jagged = 0.95f,
          .fill = { 0.060f, 0.030f, 0.130f, 1.0f }, .line = { 0.65f, 0.40f, 1.0f, 0.55f }, .line_width = 2.5f },
        { .seed = 23, .factor = 0.14f, .base_y = 900.0f, .height = 270.0f, .wavelength = 400.0f, .jagged = 0.50f,
          .fill = { 0.030f, 0.040f, 0.120f, 1.0f }, .line = { 0.35f, 0.60f, 1.0f, 0.50f }, .line_width = 2.5f },
        { .seed = 37, .factor = 0.32f, .base_y = 960.0f, .height = 170.0f, .wavelength = 300.0f, .jagged = 0.10f,
          .fill = { 0.012f, 0.050f, 0.070f, 1.0f }, .line = { 0.25f, 0.85f, 0.70f, 0.45f }, .line_width = 2.5f },
    };
    for (size_t i = 0; i < sizeof RIDGES / sizeof RIDGES[0]; i++) {
        ParallaxRidge ridge = RIDGES[i];   /* a copy: the table is const, 'bottom' is filled in here */
        ridge.bottom = bottom;
        parallax_ridge_draw(r, &ridge, camera_x);
    }
}

/* ---- 3. The trees -------------------------------------------------------------- */

/* A pine: a trunk and three tiers of needles, the lowest drawn first. */
static void draw_pine(Renderer *r, Vec2 foot, float u, float sway, float lit)
{
    const Color line = color_scale(PINE_LINE, lit), trunk = color_scale(TRUNK_LINE, lit);
    renderer_rect(r, vec2(foot.x, foot.y - 0.5f * u), 0.24f * u, u, DARK_LEAF);
    renderer_line(r, vec2(foot.x - 0.12f * u, foot.y), vec2(foot.x - 0.12f * u, foot.y - u), 2.0f, trunk);
    renderer_line(r, vec2(foot.x + 0.12f * u, foot.y), vec2(foot.x + 0.12f * u, foot.y - u), 2.0f, trunk);
    for (int tier = 0; tier < 3; tier++) {
        const float base = foot.y - (0.8f + (float)tier * 1.15f) * u, half = (1.3f - (float)tier * 0.32f) * u;
        const Vec2 left = vec2(foot.x - half + sway * (float)tier, base), right = vec2(foot.x + half + sway * (float)tier, base);
        const Vec2 tip = vec2(foot.x + sway * (float)(tier + 1) * 1.5f, base - 1.75f * u);
        renderer_triangle(r, left, right, tip, DARK_LEAF);
        renderer_line(r, left, tip, 2.5f, line);
        renderer_line(r, tip, right, 2.5f, line);
        renderer_line(r, left, right, 2.0f, color_with_alpha(line, line.a * 0.5f));
    }
}

/* A broad tree: a trunk that forks, under a clump of leaves. */
static void draw_broadleaf(Renderer *r, Vec2 foot, float u, float sway, float lit)
{
    const Color trunk = color_scale(TRUNK_LINE, lit);
    const Vec2 fork = vec2(foot.x + sway * 0.4f, foot.y - 1.7f * u);
    renderer_line(r, vec2(foot.x - 0.14f * u, foot.y), vec2(fork.x - 0.06f * u, fork.y), 2.5f, trunk);
    renderer_line(r, vec2(foot.x + 0.14f * u, foot.y), vec2(fork.x + 0.06f * u, fork.y), 2.5f, trunk);
    renderer_line(r, fork, vec2(fork.x - 0.8f * u + sway, fork.y - 0.9f * u), 2.0f, trunk);
    renderer_line(r, fork, vec2(fork.x + 0.8f * u + sway, fork.y - 0.9f * u), 2.0f, trunk);
    const Vec2 top = vec2(fork.x + sway, fork.y - 1.6f * u);
    const Vec2 centres[5] = { { top.x - 1.05f * u, top.y + 0.35f * u }, { top.x + 1.05f * u, top.y + 0.35f * u },
                              { top.x - 0.55f * u, top.y - 0.45f * u }, { top.x + 0.55f * u, top.y - 0.45f * u }, { top.x, top.y + 0.2f * u } };
    const float radii[5] = { 0.85f * u, 0.85f * u, 0.95f * u, 0.95f * u, 1.0f * u };
    clump(r, centres, radii, 5, 2.5f, DARK_LEAF, color_scale(LEAF_LINE, lit));
}

/* A bare tree: a trunk that splits in two, and each branch again ('depth'
 * times). The function calls ITSELF for each branch: recursion. 'slot'
 * and 'n' pick each fork's own angles. */
static void draw_branch(Renderer *r, Vec2 from, float angle, float length, int depth, long slot, Uint32 n, Color color)
{
    const Vec2 to = vec2(from.x + SDL_sinf(angle) * length, from.y - SDL_cosf(angle) * length);
    renderer_line(r, from, to, 1.5f + (float)depth * 0.6f, color);
    if (depth == 0) return;
    const float spread = 0.35f + 0.4f * pick(slot, STREAM_TREE, 20u + n);
    draw_branch(r, to, angle - spread, length * 0.68f, depth - 1, slot, n * 2u + 1u, color);
    draw_branch(r, to, angle + spread * 0.8f, length * 0.72f, depth - 1, slot, n * 2u + 2u, color);
}

void scenery_draw_trees(const World *w, Renderer *r, float view_min, float view_max)
{
    const long first = (long)SDL_floorf((view_min - 300.0f) / TREE_SLOT), last = (long)SDL_floorf((view_max + 300.0f) / TREE_SLOT);
    for (long s = first; s <= last; s++) {
        if (s <= 1 || pick(s, STREAM_TREE, 0) > 0.72f) continue;      /* no tree in this slot (none where the game starts) */
        const float x = ((float)s + 0.15f + 0.7f * pick(s, STREAM_TREE, 1)) * TREE_SLOT;
        if (ground_kind_at(&w->ground, x) != GROUND_LAND) continue;   /* not in the water or on a bridge */
        const float y = ground_y_at(&w->ground, x);
        if (SDL_fabsf(ground_y_at(&w->ground, x + 14.0f) - ground_y_at(&w->ground, x - 14.0f)) > 16.0f) continue;   /* not on a steep side */
        const float u = tune.tree_size * (0.75f + 0.85f * pick(s, STREAM_TREE, 2));
        const float lit = 0.6f + 0.4f * pick(s, STREAM_TREE, 3);      /* some stand farther back: dimmer */
        const float sway = SDL_sinf(w->time * 0.7f + (float)s * 1.9f) * 0.05f * u;
        const float kind = pick(s, STREAM_TREE, 4);
        const Vec2 foot = vec2(x, y + 4.0f);                           /* a little into the land, so no gap shows on a slope */
        if (kind < 0.42f) draw_pine(r, foot, u, sway, lit);
        else if (kind < 0.86f) draw_broadleaf(r, foot, u, sway, lit);
        else draw_branch(r, foot, sway * 0.02f, 1.5f * u, 3, s, 0u, color_scale(BARE_LINE, lit));
    }
}

/* ---- 4. On the land ------------------------------------------------------------ */

/* Two dim lines following the surface underneath it: layers of the land. */
static void draw_strata(const World *w, Renderer *r, float view_min, float view_max)
{
    static const float DEPTHS[2] = { 20.0f, 52.0f };
    static const float ALPHAS[2] = { 0.22f, 0.11f };
    const float step = 36.0f;
    /* Counted in whole steps (an integer): adding a float over and over drifts. */
    const long first = (long)SDL_floorf(view_min / step), last = (long)SDL_floorf(view_max / step);
    for (long n = first; n <= last; n++) {
        const float x = (float)n * step;
        if (ground_kind_at(&w->ground, x) != GROUND_LAND || ground_kind_at(&w->ground, x + step) != GROUND_LAND) continue;
        const float y0 = ground_y_at(&w->ground, x), y1 = ground_y_at(&w->ground, x + step);
        for (int i = 0; i < 2; i++) {
            renderer_line(r, vec2(x, y0 + DEPTHS[i]), vec2(x + step, y1 + DEPTHS[i]), 2.0f, color_with_alpha(GRASS_LINE, ALPHAS[i]));
        }
    }
}

/* Tufts of grass that lean with the wind; now and then one has a flower. */
static void draw_grass(const World *w, Renderer *r, float view_min, float view_max)
{
    static const Color FLOWERS[3] = { { 1.0f, 0.35f, 0.85f, 0.9f }, { 1.0f, 0.85f, 0.3f, 0.9f }, { 0.4f, 0.9f, 1.0f, 0.9f } };
    const long first = (long)SDL_floorf(view_min / GRASS_SLOT), last = (long)SDL_floorf(view_max / GRASS_SLOT);
    for (long s = first; s <= last; s++) {
        if (pick(s, STREAM_GRASS, 0) > 0.62f) continue;
        const float x = ((float)s + pick(s, STREAM_GRASS, 1)) * GRASS_SLOT;
        if (ground_kind_at(&w->ground, x) != GROUND_LAND) continue;
        const float y = ground_y_at(&w->ground, x);
        const float wind = SDL_sinf(w->time * 1.6f + x * 0.011f) * 3.0f;
        const float tall = 8.0f + 12.0f * pick(s, STREAM_GRASS, 2);
        for (int blade = -1; blade <= 1; blade++) {
            const float lean = (float)blade * 4.0f + wind;
            renderer_line(r, vec2(x + (float)blade * 2.0f, y), vec2(x + lean, y - tall * (blade == 0 ? 1.0f : 0.7f)), 1.5f, GRASS_LINE);
        }
        if (pick(s, STREAM_GRASS, 3) < 0.13f) {
            const int which = (int)(pick(s, STREAM_GRASS, 4) * 3.0f) % 3;
            renderer_glow(r, vec2(x + wind, y - tall - 2.0f), 6.0f, FLOWERS[which]);
        }
    }
}

static void draw_bushes(const World *w, Renderer *r, float view_min, float view_max)
{
    const long first = (long)SDL_floorf((view_min - 80.0f) / BUSH_SLOT), last = (long)SDL_floorf((view_max + 80.0f) / BUSH_SLOT);
    for (long s = first; s <= last; s++) {
        if (s <= 1 || pick(s, STREAM_BUSH, 0) > 0.45f) continue;
        const float x = ((float)s + pick(s, STREAM_BUSH, 1)) * BUSH_SLOT;
        if (ground_kind_at(&w->ground, x) != GROUND_LAND) continue;
        const float y = ground_y_at(&w->ground, x), u = 11.0f + 9.0f * pick(s, STREAM_BUSH, 2);
        const Vec2 centres[3] = { { x - u, y - u * 0.5f }, { x + u, y - u * 0.5f }, { x, y - u } };
        const float radii[3] = { u * 0.9f, u * 0.9f, u * 1.1f };
        clump(r, centres, radii, 3, 2.0f, DARK_LEAF, color_with_alpha(PINE_LINE, 0.7f));
    }
}

static void draw_rocks(const World *w, Renderer *r, float view_min, float view_max)
{
    const long first = (long)SDL_floorf((view_min - 80.0f) / ROCK_SLOT), last = (long)SDL_floorf((view_max + 80.0f) / ROCK_SLOT);
    for (long s = first; s <= last; s++) {
        if (s <= 1 || pick(s, STREAM_ROCK, 0) > 0.40f) continue;
        const float x = ((float)s + pick(s, STREAM_ROCK, 1)) * ROCK_SLOT;
        if (ground_kind_at(&w->ground, x) != GROUND_LAND) continue;
        const float y = ground_y_at(&w->ground, x) + 3.0f, u = 12.0f + 16.0f * pick(s, STREAM_ROCK, 2);
        /* Five corners: a lopsided lump. The fill is a fan from the first corner. */
        const Vec2 p[5] = { { x - u, y }, { x - u * 0.7f, y - u * (0.5f + 0.4f * pick(s, STREAM_ROCK, 3)) }, { x + u * 0.1f, y - u * 0.9f },
                            { x + u * 0.8f, y - u * (0.3f + 0.4f * pick(s, STREAM_ROCK, 4)) }, { x + u, y } };
        for (int i = 1; i < 4; i++) renderer_triangle(r, p[0], p[i], p[i + 1], ROCK_FILL);
        for (int i = 0; i < 4; i++) renderer_line(r, p[i], p[i + 1], 2.0f, ROCK_LINE);
    }
}

void scenery_draw_growth(const World *w, Renderer *r, float view_min, float view_max)
{
    draw_strata(w, r, view_min, view_max);
    draw_rocks(w, r, view_min, view_max);
    draw_bushes(w, r, view_min, view_max);
    draw_grass(w, r, view_min, view_max);
}
