/* =============================================================================
 * game/backdrop.c: the menus' scene (see backdrop.h)
 *
 * One camera for both functions, a pure function of the clock. The engine's
 * title screens call backdrop_draw_title and then backdrop_draw; the other
 * screens only backdrop_draw. The stars must be drawn BEFORE the planet
 * (or they would show through it), so the title draws them itself and
 * remembers the tick it drew them for: a 'static' variable, kept between
 * calls, that only tells backdrop_draw not to draw them twice. It is
 * drawing's own memory; the game's rules never see it.
 * ============================================================================= */

#include "game/backdrop.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/scene.h"
#include "game/shapes.h"
#include "game/sky.h"
#include "render3d/mesh3d_oriented.h"

static Uint64 stars_drawn_for = 0;   /* tick + 1 the title last drew the stars for (0: never) */

static void menu_view(View3R *v, float t)
{
    const float a = t * tune.menu_orbit_speed;
    const Vec3 eye = vec3(SDL_cosf(a) * tune.menu_orbit_radius, tune.menu_orbit_height + 120.0f * SDL_sinf(t * 0.07f), SDL_sinf(a) * tune.menu_orbit_radius);
    /* It looks above the station, so the station sits low on the screen, under the menus. */
    Basis3 b = { .forward = vec3_normalise(vec3_sub(vec3(0.0f, tune.menu_look_height, 0.0f), eye), vec3(0.0f, 0.0f, 1.0f)), .up = vec3(0.0f, 1.0f, 0.0f) };
    b = basis3_orthonormalise(&b);
    /* A slow roll: the horizon tips one way and back. */
    const float roll = 0.12f * SDL_sinf(t * 0.05f);
    b.up = vec3_add(vec3_scale(b.up, SDL_cosf(roll)), vec3_scale(b.right, SDL_sinf(roll)));
    b = basis3_orthonormalise(&b);
    scene_view(v, eye, &b);
}

void backdrop_draw(Renderer *r, const Art *art, Uint64 tick, float alpha, float strength, const Color *lights)
{
    (void)art;
    (void)lights;
    if (stars_drawn_for == tick + 1 || strength <= 0.0f) return;
    const float t = ((float)tick + alpha) * GAME_TICK_DT;
    View3R v;
    menu_view(&v, t);
    sky_stars(r, &v, strength, t);
}

/* A fighter flying a circle round the station, banked into the turn. */
static void draw_circuit(Renderer *r, const View3R *v, float t)
{
    const float a = t * 0.35f, rad = tune.station_ring * 1.7f;
    const Vec3 pos = vec3(SDL_cosf(a) * rad, 160.0f, SDL_sinf(a) * rad);
    const Basis3 b = basis3_from_yaw_pitch_roll(SDL_atan2f(-SDL_sinf(a), SDL_cosf(a)), 0.0f, -0.6f);
    static const Vec3 LIGHT = { 0.62f, 0.35f, -0.70f };
    const Mesh3OrientedStyle style = { .base = { .palette = shapes_fighter_palette(SHIP_BALANCED), .line_width = 2.0f, .brightness = 1.0f, .light = &LIGHT, .ambient = 0.4f } };
    mesh3_draw_oriented_roll(r, v, &LANCER_MESH, pos, tune.fighter_size * 1.5f, &b, &style);
}

void backdrop_draw_title(Renderer *r, const Art *art, Uint64 tick, float alpha)
{
    (void)art;
    const float t = ((float)tick + alpha) * GAME_TICK_DT;
    View3R v;
    menu_view(&v, t);
    sky_stars(r, &v, 1.0f, t);
    stars_drawn_for = tick + 1;
    sky_planet(r, &v, 1.0f);
    /* The fighter is drawn before the station when it is beyond the middle, after it when nearer. */
    const float a = t * 0.35f, rad = tune.station_ring * 1.7f;
    const bool behind = view3r_depth(&v, vec3(SDL_cosf(a) * rad, 160.0f, SDL_sinf(a) * rad)) > view3r_depth(&v, vec3(0.0f, 0.0f, 0.0f));
    if (behind) draw_circuit(r, &v, t);
    scene_draw_station(r, &v, t * tune.station_spin, NULL, t);
    if (!behind) draw_circuit(r, &v, t);
}
