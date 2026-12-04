/* =============================================================================
 * tests/test_orbit_parts.c: PerDia Orbit's shapes, its drawing and its words
 *
 * The drawing is tested with the engine's COLLECTING renderer
 * (renderer_begin_collect, render/renderer.h): world_draw runs as in the
 * game, but its vertices go into an array here instead of to a GPU, so a
 * test can count them, see where they landed and make sure none was
 * dropped. The buffer is as big as a real frame's (RENDERER_MAX_VERTICES),
 * so "nothing dropped" here means nothing dropped on the screen.
 * ============================================================================= */

#include "test_common.h"

#include <math.h>   /* isfinite */
#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/shapes.h"
#include "render/renderer.h"
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "render/vecfont.h"   /* vecfont_drawable */

/* A closed shape's faces must turn outwards (cross(b - a, c - a) pointing
 * away from its middle), or back-face culling would hide the near side. */
static void check_outwards(const Mesh3 *m)
{
    Vec3 mid = vec3(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < m->point_count; i++) mid = vec3_add(mid, vec3_scale(m->points[i], 1.0f / (float)m->point_count));
    for (int f = 0; f < m->face_count; f++) {
        const Mesh3Face *face = &m->faces[f];
        const Vec3 a = m->points[face->a], b = m->points[face->b], c = m->points[face->c];
        const Vec3 n = vec3_cross(vec3_sub(b, a), vec3_sub(c, a));
        const Vec3 centre = vec3_scale(vec3_add(vec3_add(a, b), c), 1.0f / 3.0f);
        CHECK(vec3_dot(n, vec3_sub(centre, mid)) > 0.0f);
    }
}

static void test_meshes(void)
{
    const Mesh3 *closed[] = { &RAIDER_MESH, &BOMBER_MESH, &MINE_MESH, &ROCK_A_MESH, &ROCK_B_MESH, &CRATE_MESH, &CELL_MESH };
    for (size_t k = 0; k < SDL_arraysize(closed); k++) {
        CHECK(shapes_closed(closed[k]));
        check_outwards(closed[k]);
    }
    for (int s = 0; s < SHIP_COUNT; s++) {
        const Mesh3 *m = shapes_fighter((ShipType)s);
        CHECK(!shapes_closed(m) && m->point_count <= MESH3_MAX_POINTS && m->face_count <= MESH3_MAX_FACES);
        for (int f = 0; f < m->face_count; f++) {
            CHECK(m->faces[f].a < m->point_count && m->faces[f].b < m->point_count && m->faces[f].c < m->point_count);
            CHECK(m->faces[f].fill < SHAPE_PALETTE && m->faces[f].line < SHAPE_PALETTE);
        }
    }
    CHECK(shapes_fighter(SHIP_FAST) != shapes_fighter(SHIP_HEAVY) && shapes_rock(0) != shapes_rock(1));
}

static Vertex buffer[RENDERER_MAX_VERTICES];

/* Draws one frame of 'w' and checks it: something drawn, nothing dropped,
 * every vertex a real number. (Far off the screen is allowed: a wall cut
 * at the near plane ends there, magnified by focal / near.) Returns how
 * many vertices. */
static Uint32 draw_frame(const World *w)
{
    static Renderer r;
    renderer_begin_collect(&r, buffer, RENDERER_MAX_VERTICES);
    world_draw(w, &r, NULL, 0, 0.5f);
    const RendererStats st = renderer_stats(&r);
    CHECK(st.vertices > 0 && st.dropped == 0);
    Uint32 count = 0;
    const Vertex *v = renderer_collected(&r, &count);
    Uint32 bad = 0;
    for (Uint32 i = 0; i < count; i++) {
        if (isfinite(v[i].x) && isfinite(v[i].y) && SDL_fabsf(v[i].x) < 1.0e7f && SDL_fabsf(v[i].y) < 1.0e7f) continue;
        if (bad++ == 0) fprintf(stderr, "vertex %u of %u is at (%g, %g)\n", i, count, (double)v[i].x, (double)v[i].y);
    }
    CHECK(bad == 0);
    return count;
}

/* The game drawn from the start, mid-fight, and from inside the dock with
 * the camera rolled (the clipped walls), and with the swarm on the hull. */
static void test_drawing(void)
{
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 31, DIFFICULTY_NORMAL);
    const Uint32 outside = draw_frame(&w);
    run_ticks(&w, &in, GAME_TICK_RATE * 6);
    draw_frame(&w);
    /* Inside the dock, nose down, rolled: the walls round the camera are cut, not dropped. */
    w.fighter.pos = w.fighter.prev_pos = vec3(0.0f, tune.hub_height * 0.3f, 0.0f);
    w.cam.q = w.cam.prev_q = quat_from_yaw_pitch_roll(0.3f, SDL_PI_F * 0.5f, 0.7f);
    w.cam.pos = w.cam.prev_pos = vec3(0.0f, tune.hub_height * 0.5f, 0.0f);
    const Uint32 inside = draw_frame(&w);
    CHECK(inside > 600 && outside > 0);
    /* The swarm over half the hull, seen from outside. */
    for (int u = 0; u < HULL_U; u += 2) {
        for (int v = 0; v < HULL_V; v++) spread_take(&w.station.swarm, u, v);
    }
    w.cam.q = w.cam.prev_q = quat_identity();
    w.cam.pos = w.cam.prev_pos = vec3(0.0f, 300.0f, -1600.0f);
    draw_frame(&w);
    /* The cockpit view and a fighter in the middle of a cloud of explosions. */
    w.cockpit = true;
    for (int k = 0; k < 20; k++) particles3_explosion(&w.fx, vec3(0.0f, 300.0f, -1500.0f + (float)k * 10.0f), (Color){ 1, 1, 1, 1 }, 10.0f, 30);
    draw_frame(&w);
    /* The game over screen. */
    w.phase = PHASE_GAME_OVER;
    w.phase_time = 10.0f;
    draw_frame(&w);
}

/* Every word the game puts on screen has a glyph of its own in the vector
 * font: printable ASCII (render/vecfont.h). A control character would draw
 * nothing and a byte past ASCII (an accented letter) a '?'. */
static bool drawable(const char *s)
{
    return vecfont_drawable(s);
}

static void test_words(void)
{
    CHECK(howto_page_count() >= 1);
    for (int p = 0; p < howto_page_count(); p++) {
        CHECK(drawable(howto_title(p)) && howto_line_count(p) >= 1);
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_name(p, l)) && drawable(howto_line(p, l)));
    }
    for (int s = 0; s < SHIP_COUNT; s++) {
        const ShipDef *d = ship_def((ShipType)s);
        CHECK(drawable(d->name) && drawable(d->about) && drawable(d->unlock_text));
        char lines[LAUNCH_LINES_MAX][LAUNCH_LINE_LEN];
        CHECK(orbit_launch_lines(s, lines, LAUNCH_LINES_MAX) == 1);
        CHECK(drawable(lines[0]));
    }
    for (int m = 0; m < MODE_COUNT; m++) CHECK(drawable(game_mode_name((GameMode)m)) && drawable(game_mode_about((GameMode)m)));
    /* What the station's radio says (the lines in the rules). */
    static World w;
    Input in;
    memset(&in, 0, sizeof in);
    start_game(&w, 37, DIFFICULTY_NORMAL);
    CHECK(drawable(w.radio.text));
    CHECK(orbit_ship_achievement(SHIP_HEAVY) != NULL && orbit_ship_achievement(SHIP_BALANCED) == NULL);
}

int main(void)
{
    tuning_reset(&tune);
    test_meshes();
    test_drawing();
    test_words();
    return test_finish();
}
