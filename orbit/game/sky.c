/* =============================================================================
 * game/sky.c: stars, planet, rings and dust (see sky.h)
 * ============================================================================= */

#include "game/sky.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render3d/sky3d.h"

enum { PLANET_SEGMENTS = 64, PLANET_BANDS = 9, RING_LINES = 5, RING_SEGMENTS = 96 };

static const Color PLANET_DARK = { 0.09f, 0.03f, 0.12f, 1.0f };
static const Color BAND_COLORS[2] = { { 1.0f, 0.45f, 0.25f, 1.0f }, { 0.9f, 0.3f, 0.75f, 1.0f } };
static const Color RING_COLOR = { 0.6f, 0.75f, 1.0f, 1.0f };
static const Color SUN_COLOR = { 1.0f, 0.85f, 0.6f, 1.0f };

/* Where the planet, its pole and the sun are, seen from anywhere (length 1). */
static const Vec3 PLANET_DIR = { -0.45f, -0.22f, 0.865f };
static const Vec3 PLANET_POLE = { 0.25f, 0.95f, 0.18f };
static const Vec3 SUN_DIR = { 0.62f, 0.35f, -0.70f };

/* The stars and the dust are the engine's (render3d/sky3d.h), in its
 * default look, which is this game's. */
void sky_stars(Renderer *r, const View3R *v, float strength, float time)
{
    const Sky3Stars stars = sky3_stars_default(tune.sky_distance);
    sky3_draw_stars(r, v, &stars, strength, time);
}

/* Two directions at right angles to 'n' and to each other: the plane of a circle round it. */
static void plane_of(Vec3 n, Vec3 *e1, Vec3 *e2)
{
    *e1 = vec3_normalise(vec3_cross(n, SDL_fabsf(n.y) < 0.9f ? vec3(0.0f, 1.0f, 0.0f) : vec3(1.0f, 0.0f, 0.0f)), vec3(1.0f, 0.0f, 0.0f));
    *e2 = vec3_cross(n, *e1);
}

/* The ring's lines: the half beyond the planet's middle ('far' true) or the
 * near half. The far half is drawn before the planet's disc, which then
 * covers what is behind it; the near half after. */
static void draw_rings(Renderer *r, const View3R *v, Vec3 centre, float radius, bool far, float strength)
{
    Vec3 e1, e2;
    plane_of(PLANET_POLE, &e1, &e2);
    const float centre_depth = view3r_depth(v, centre);
    for (int k = 0; k < RING_LINES; k++) {
        const float rr = radius * (1.45f + 0.18f * (float)k + (k == 3 ? 0.06f : 0.0f));
        const float lit = (k == 2 ? 0.25f : 0.55f) * strength;
        Vec3 prev = vec3_add(centre, vec3_scale(e1, rr));
        for (int s = 1; s <= RING_SEGMENTS; s++) {
            const float a = (float)s / (float)RING_SEGMENTS * 2.0f * SDL_PI_F;
            const Vec3 p = vec3_add(centre, vec3_add(vec3_scale(e1, rr * SDL_cosf(a)), vec3_scale(e2, rr * SDL_sinf(a))));
            const bool beyond = view3r_depth(v, vec3_lerp(prev, p, 0.5f)) > centre_depth;
            Vec2 sa, sb;
            if (beyond == far && view3r_project(v, prev, &sa, NULL) && view3r_project(v, p, &sb, NULL)) {
                renderer_line(r, sa, sb, 1.6f, color_scale(RING_COLOR, lit));
            }
            prev = p;
        }
    }
}

/* The disc, its bands of cloud (the half facing the eye), and its rim lit on the sun's side. */
static void draw_globe(Renderer *r, const View3R *v, Vec3 centre, float radius, float strength)
{
    Vec2 mid;
    float depth = 0.0f;
    if (!view3r_project(v, centre, &mid, &depth)) return;
    const float px = v->base.focal * radius / depth;   /* its radius on the screen */
    Vec2 prev = vec2(mid.x + px, mid.y);
    for (int s = 1; s <= PLANET_SEGMENTS; s++) {
        const float a = (float)s / (float)PLANET_SEGMENTS * 2.0f * SDL_PI_F;
        const Vec2 p = vec2(mid.x + px * SDL_cosf(a), mid.y + px * SDL_sinf(a));
        renderer_triangle(r, mid, prev, p, PLANET_DARK);
        prev = p;
    }
    Vec3 e1, e2;
    plane_of(PLANET_POLE, &e1, &e2);
    const Vec3 to_eye = vec3_normalise(vec3_sub(v->base.eye, centre), vec3(0.0f, 0.0f, -1.0f));
    for (int b = 1; b < PLANET_BANDS; b++) {
        const float lat = ((float)b / (float)PLANET_BANDS - 0.5f) * SDL_PI_F;
        const float ring = SDL_cosf(lat) * radius, up = SDL_sinf(lat) * radius;
        Vec3 last = vec3(0.0f, 0.0f, 0.0f);
        bool had = false;
        for (int s = 0; s <= PLANET_SEGMENTS; s++) {
            const float a = (float)s / (float)PLANET_SEGMENTS * 2.0f * SDL_PI_F;
            const Vec3 off = vec3_add(vec3_scale(PLANET_POLE, up), vec3_add(vec3_scale(e1, ring * SDL_cosf(a)), vec3_scale(e2, ring * SDL_sinf(a))));
            const Vec3 p = vec3_add(centre, off);
            const bool front = vec3_dot(off, to_eye) > 0.0f;
            const float sun = 0.25f + 0.75f * clampf(vec3_dot(vec3_scale(off, 1.0f / radius), SUN_DIR) + 0.3f, 0.0f, 1.0f);
            Vec2 sa, sb;
            if (had && front && view3r_project(v, last, &sa, NULL) && view3r_project(v, p, &sb, NULL)) {
                renderer_line(r, sa, sb, 2.0f, color_scale(BAND_COLORS[b % 2], sun * 0.8f * strength));
            }
            last = p;
            had = front;
        }
    }
    /* The rim: brighter where the sun lights it. */
    const Vec3 sun_side = vec3_normalise(vec3_sub(SUN_DIR, vec3_scale(to_eye, vec3_dot(SUN_DIR, to_eye))), vec3(1.0f, 0.0f, 0.0f));
    for (int s = 0; s < PLANET_SEGMENTS; s++) {
        const float a0 = (float)s / (float)PLANET_SEGMENTS * 2.0f * SDL_PI_F, a1 = (float)(s + 1) / (float)PLANET_SEGMENTS * 2.0f * SDL_PI_F;
        const Vec2 pa = vec2(mid.x + px * SDL_cosf(a0), mid.y + px * SDL_sinf(a0)), pb = vec2(mid.x + px * SDL_cosf(a1), mid.y + px * SDL_sinf(a1));
        Vec2 sun_screen;
        float lit = 0.3f;
        if (view3r_project(v, vec3_add(centre, vec3_scale(sun_side, radius)), &sun_screen, NULL)) {
            const Vec2 d = vec2_sub(sun_screen, mid), q = vec2_sub(vec2_lerp(pa, pb, 0.5f), mid);
            const float c = (d.x * q.x + d.y * q.y) / SDL_max(0.001f, vec2_length(d) * vec2_length(q));
            lit = 0.3f + 1.2f * clampf(c, 0.0f, 1.0f);
        }
        renderer_line(r, pa, pb, 2.5f, color_scale(BAND_COLORS[0], lit * strength));
    }
}

void sky_planet(Renderer *r, const View3R *v, float strength)
{
    Vec2 sun;
    if (view3r_project(v, vec3_add(v->base.eye, vec3_scale(SUN_DIR, tune.sky_distance)), &sun, NULL)) {
        renderer_glow(r, sun, 220.0f, color_scale(SUN_COLOR, 0.35f * strength));
        renderer_glow(r, sun, 45.0f, color_scale(SUN_COLOR, 1.6f * strength));
    }
    const Vec3 centre = vec3_add(v->base.eye, vec3_scale(PLANET_DIR, tune.sky_distance));
    const float radius = tune.sky_distance * tune.planet_size;
    draw_rings(r, v, centre, radius, true, strength);
    draw_globe(r, v, centre, radius, strength);
    draw_rings(r, v, centre, radius, false, strength);
}

void sky_dust(Renderer *r, const View3R *v, Vec3 vel)
{
    const Sky3Dust dust = sky3_dust_default(tune.dust_box, tune.dust_streak);
    sky3_draw_dust(r, v, &dust, vel);
}
