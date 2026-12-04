/* =============================================================================
 * game/lab_far_bodies.c: the FAR BODIES lab (see lab_far_bodies.h)
 *
 * The camera's eye is at the ORIGIN of every view drawn here: each place is
 * kept relative to the eye (world place minus the eye's), so a ship a few
 * units ahead stays exact however far the eye is from the planet's centre.
 * The planet's centre is the world's origin; the eye flies along a path
 * from forty radii away to right over the planet's top, three thousandths of
 * a radius above its surface, looking a little up: the horizon is in the
 * lower part of the screen and the ship passes over the planet's surface.
 *
 * A sphere is drawn from its OUTLINE: the circle where the lines from the
 * eye just touch it. That circle, filled, covers exactly what the sphere
 * covers on the screen, and it is drawn with the near-plane clipping of
 * render3d/clip3d.h, so it stays right when the planet fills the view and
 * its centre is behind the camera. Lines of latitude are drawn only where
 * they are on the side facing the eye.
 * ============================================================================= */

#include "game/lab_far_bodies.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "render/font.h"
#include "render3d/clip3d.h"
#include "render3d/farscale3d.h"
#include "render3d/mesh3d_oriented.h"
#include "render3d/orient3d.h"
#include "render3d/painter3d.h"

/* The lab's numbers: world units, seconds and radians. */
static const float PLANET_RADIUS = 6.0e8f;
static const float START_AWAY    = 40.0f;     /* the path's start: this many radii before the planet's centre */
static const float PASS_END      = 0.0f;      /* its end: this many radii past the top (0: right over it) */
static const float ALTITUDE      = 0.003f;    /* the eye's height above the planet's top, in radii */
static const float MOON_ORBIT    = 2.2f;      /* the moon's distance from the planet's centre, in radii */
static const float MOON_RADIUS   = 0.27f;     /* in planet radii */
static const float MOON_RATE     = 0.35f;     /* radians a second round its orbit */
static const float SHIP_AHEAD    = 60.0f;     /* the ship: this far ahead of the eye */
static const float SHIP_BELOW    = 10.0f;     /* this far below it */
static const float SHIP_SWING    = 30.0f;     /* and swinging this far either side */
static const float SHIP_RATE     = 0.8f;      /* radians a second of its swing */
static const float SHIP_SIZE     = 2.5f;
static const float PATH_RATE     = 0.14f;     /* the share of the path flown in a second at a full push */
static const float VIEW_PITCH    = -0.1f;     /* the camera looks this far down (up: less than 0) */
static const float VIEW_FOV      = 1.2f;
static const float VIEW_NEAR     = 0.5f;
static const FarScale3 FAR       = { 1000.0f, 50000.0f };   /* knee and cap: the fixes' compression */
enum { OUTLINE_STEPS = 64, RING_STEPS = 48, RING_COUNT = 5, MERIDIANS = 8 };
static const float LINE_WIDTH    = 2.5f;
static const float TEXT_SIZE     = 22.0f;

/* The painter's kinds. */
enum { ITEM_PLANET, ITEM_MOON, ITEM_SHIP };
static const char *const ITEM_NAMES[3] = { "PLANET", "MOON", "SHIP" };

/* Colours: art direction, so they stay in code. */
static const Color PLANET_FILL = { 0.02f, 0.06f, 0.10f, 1.0f };
static const Color PLANET_LINE = { 0.25f, 0.85f, 1.0f, 1.0f };
static const Color MOON_FILL   = { 0.10f, 0.03f, 0.08f, 1.0f };
static const Color MOON_LINE   = { 1.0f, 0.35f, 0.8f, 1.0f };
static const Color SHIP_FILL   = { 0.12f, 0.10f, 0.02f, 1.0f };
static const Color SHIP_LINE   = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color ON_COLOR    = { 0.45f, 1.0f, 0.45f, 1.0f };
static const Color OFF_COLOR   = { 1.0f, 0.35f, 0.3f, 1.0f };
static const Color TEXT        = { 0.55f, 0.7f, 0.85f, 1.0f };

/* The ship: a dart pointing along its own +z (render3d/mesh3d.h). */
static const Vec3 SHIP_POINTS[4] = { { 0, 0, 2 }, { -1.2f, 0, -1 }, { 1.2f, 0, -1 }, { 0, 0.6f, -0.8f } };
static const Mesh3Face SHIP_FACES[4] = {
    { 0, 1, 3, 0, 1, MESH3_EDGES_ALL }, { 0, 3, 2, 0, 1, MESH3_EDGES_ALL },
    { 1, 2, 3, 0, 1, MESH3_EDGES_ALL }, { 0, 2, 1, 0, 1, MESH3_EDGES_ALL },
};
static const Mesh3 SHIP = { SHIP_POINTS, 4, NULL, 0, SHIP_FACES, 4 };

void lab_far_bodies_start(LabFarBodies *s, Uint64 seed)
{
    (void)seed;   /* no randomness: the path, the orbit and the swing are all fixed */
    s->fixes = 1;
    s->moon_turn = s->prev_moon_turn = 2.0f;
}

void lab_far_bodies_update(LabFarBodies *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_path = s->path;
    s->prev_moon_turn = s->moon_turn;
    s->prev_ship_turn = s->ship_turn;
    /* MOVE_Y is -1 for W: W flies in. */
    s->path = clampf(s->path - in->move_y * PATH_RATE * t->dt, 0.0f, 1.0f);
    s->moon_turn += MOON_RATE * t->dt;
    s->ship_turn += SHIP_RATE * t->dt;
    const float turn = 2.0f * SDL_PI_F;   /* kept within a turn, last tick's value with it, so the blend never jumps */
    if (s->moon_turn > turn) { s->moon_turn -= turn; s->prev_moon_turn -= turn; }
    if (s->ship_turn > turn) { s->ship_turn -= turn; s->prev_ship_turn -= turn; }
    if (input_pressed(in, ACTION_FIRE)) {
        s->fixes = !s->fixes;
        s->toggles++;
        lab_emit(t, EVT_LAB_PING, s->fixes, (float)GAME_WIDTH * 0.5f);
    }
}

/* Where the eye is along the path, relative to the planet's centre. The
 * cube of the share left makes the far part quick and the close pass slow. */
static Vec3 eye_at(float path)
{
    const float left = 1.0f - path;
    const float z = PASS_END - (PASS_END + START_AWAY) * left * left * left;
    return vec3(0.0f, PLANET_RADIUS * (1.0f + ALTITUDE), PLANET_RADIUS * z);
}

/* The three things of the scene, relative to the eye, for frame 'alpha'. */
typedef struct FarScene {
    Vec3  planet, moon, ship;   /* centres, relative to the eye */
    float ship_yaw;             /* the way the ship points: the way it is swinging */
    float distance;             /* the planet's centre from the eye, true */
} FarScene;

static FarScene scene_at(const LabFarBodies *s, float alpha)
{
    FarScene sc;
    const Vec3 eye = eye_at(s->prev_path + (s->path - s->prev_path) * alpha);
    const float moon = s->prev_moon_turn + (s->moon_turn - s->prev_moon_turn) * alpha;
    const float swing = s->prev_ship_turn + (s->ship_turn - s->prev_ship_turn) * alpha;
    const float orbit = MOON_ORBIT * PLANET_RADIUS;
    sc.planet = vec3_scale(eye, -1.0f);   /* the planet's centre is the origin of the world */
    sc.moon = vec3_sub(vec3(orbit * SDL_cosf(moon), orbit * 0.25f * SDL_sinf(moon), orbit * SDL_sinf(moon)), eye);
    sc.ship = vec3(SHIP_SWING * SDL_sinf(swing), -SHIP_BELOW, SHIP_AHEAD);
    sc.ship_yaw = SDL_cosf(swing) >= 0.0f ? SDL_PI_F * 0.5f : -SDL_PI_F * 0.5f;   /* east or west */
    sc.distance = vec3_length(sc.planet);
    return sc;
}

/* Two directions at right angles to 'a' (length 1) and to each other. */
static void across(Vec3 a, Vec3 *u, Vec3 *w)
{
    const Vec3 up = SDL_fabsf(a.y) < 0.9f ? vec3(0.0f, 1.0f, 0.0f) : vec3(1.0f, 0.0f, 0.0f);
    *u = vec3_normalise(vec3_cross(a, up), vec3(1.0f, 0.0f, 0.0f));
    *w = vec3_cross(*u, a);
}

/* Lines of latitude and longitude, each piece only where it faces the eye
 * (a point p of the sphere faces the eye at the origin when
 * (p - centre) . (0 - centre) > radius^2). */
static void sphere_grid(Renderer *r, const View3R *v, Vec3 centre, float radius, Color line)
{
    const Vec3 to_eye = vec3_scale(centre, -1.0f);
    const float r2 = radius * radius;
    for (int k = 0; k < RING_COUNT + MERIDIANS; k++) {
        Vec3 prev = vec3(0.0f, 0.0f, 0.0f);
        bool prev_seen = false;
        for (int i = 0; i <= RING_STEPS; i++) {
            const float a = 2.0f * SDL_PI_F * (float)i / (float)RING_STEPS;
            Vec3 dir;
            if (k < RING_COUNT) {   /* a ring of latitude, from 60 degrees south to 60 north */
                const float lat = ((float)k - (float)(RING_COUNT - 1) * 0.5f) * (SDL_PI_F / 6.0f);
                dir = vec3(SDL_cosf(lat) * SDL_cosf(a), SDL_sinf(lat), SDL_cosf(lat) * SDL_sinf(a));
            } else {                /* a meridian, pole to pole and round */
                const float lon = (float)(k - RING_COUNT) * (SDL_PI_F / (float)MERIDIANS);
                dir = vec3(SDL_sinf(a) * SDL_cosf(lon), SDL_cosf(a), SDL_sinf(a) * SDL_sinf(lon));
            }
            const Vec3 off = vec3_scale(dir, radius);
            const bool seen = vec3_dot(off, to_eye) > r2;
            const Vec3 p = vec3_add(centre, off);
            if (seen && prev_seen) view3r_line(r, v, prev, p, LINE_WIDTH * 0.6f, color_scale(line, 0.55f));
            prev = p;
            prev_seen = seen;
        }
    }
}

/* A sphere, the eye at the origin: its outline filled and drawn, and the grid. */
static void draw_sphere(Renderer *r, const View3R *v, Vec3 centre, float radius, Color fill, Color line)
{
    const float d = vec3_length(centre);
    if (!(d > radius)) return;   /* the eye inside it: nothing sensible to draw */
    const float k = radius / d;
    const Vec3 a = vec3_scale(centre, 1.0f / d);
    const Vec3 middle = vec3_scale(a, d * (1.0f - k * k));   /* the outline circle's middle, along the line to the centre */
    const float rim = radius * SDL_sqrtf(1.0f - k * k);     /* and its radius */
    Vec3 u, w;
    across(a, &u, &w);
    Vec3 prev = vec3_add(middle, vec3_scale(u, rim));
    for (int i = 1; i <= OUTLINE_STEPS; i++) {
        const float t = 2.0f * SDL_PI_F * (float)i / (float)OUTLINE_STEPS;
        const Vec3 p = vec3_add(middle, vec3_add(vec3_scale(u, rim * SDL_cosf(t)), vec3_scale(w, rim * SDL_sinf(t))));
        view3r_triangle(r, v, middle, prev, p, fill);
        prev = p;
    }
    sphere_grid(r, v, centre, radius, line);
    prev = vec3_add(middle, vec3_scale(u, rim));
    for (int i = 1; i <= OUTLINE_STEPS; i++) {
        const float t = 2.0f * SDL_PI_F * (float)i / (float)OUTLINE_STEPS;
        const Vec3 p = vec3_add(middle, vec3_add(vec3_scale(u, rim * SDL_cosf(t)), vec3_scale(w, rim * SDL_sinf(t))));
        view3r_line(r, v, prev, p, LINE_WIDTH, line);
        prev = p;
    }
}

static void draw_ship(Renderer *r, const View3R *v, const FarScene *sc)
{
    const Basis3 turn = basis3_from_yaw_pitch_roll(sc->ship_yaw, 0.0f, 0.25f);
    const Color palette[2] = { SHIP_FILL, SHIP_LINE };   /* a local array: only read during the call */
    Mesh3OrientedStyle style = mesh3_oriented_style_default();
    style.base.palette = palette;
    style.base.line_width = LINE_WIDTH;
    mesh3_draw_oriented_roll(r, v, &SHIP, sc->ship, SHIP_SIZE, &turn, &style);
}

/* The scene: into the painter with the keys of the mode, sorted, drawn.
 * Writes the order drawn into 'order' (the labels show it) and how far the
 * planet was drawn into '*drawn_at'. */
static void draw_scene(const LabFarBodies *s, Renderer *r, const View3R *v, const FarScene *sc, int order[3], float *drawn_at)
{
    const Vec3 eye = vec3(0.0f, 0.0f, 0.0f);
    FarScale3Body planet, moon;
    if (s->fixes) {
        planet = farscale3_body(&FAR, eye, sc->planet, PLANET_RADIUS);
        moon = farscale3_body(&FAR, eye, sc->moon, PLANET_RADIUS * MOON_RADIUS);
    } else {   /* as they are, keyed by the depth of the centre along the view */
        planet.centre = sc->planet;
        planet.radius = PLANET_RADIUS;
        planet.key = view3r_depth(v, sc->planet);
        moon.centre = sc->moon;
        moon.radius = PLANET_RADIUS * MOON_RADIUS;
        moon.key = view3r_depth(v, sc->moon);
    }
    static Painter3 painter;   /* 'static': too big for the stack */
    painter3_clear(&painter);
    painter3_add(&painter, planet.key, ITEM_PLANET, 0);
    painter3_add(&painter, moon.key, ITEM_MOON, 0);
    painter3_add(&painter, s->fixes ? farscale3_point_key(eye, sc->ship) : view3r_depth(v, sc->ship), ITEM_SHIP, 0);
    painter3_sort(&painter);
    for (int k = 0; k < 3; k++) order[k] = -1;
    for (int k = 0; k < painter.count && k < 3; k++) {
        const int kind = painter.items[k].kind;
        order[k] = kind;
        if (kind == ITEM_PLANET) draw_sphere(r, v, planet.centre, planet.radius, PLANET_FILL, PLANET_LINE);
        else if (kind == ITEM_MOON) draw_sphere(r, v, moon.centre, moon.radius, MOON_FILL, MOON_LINE);
        else draw_ship(r, v, sc);
    }
    *drawn_at = vec3_length(planet.centre);
}

static void draw_labels(const LabFarBodies *s, Renderer *r, const FarScene *sc, const int order[3], float drawn_at)
{
    const float x = 60.0f;
    const Color mode = s->fixes ? ON_COLOR : OFF_COLOR;
    font_draw_text(r, s->fixes ? "FIXES ON" : "FIXES OFF", vec2(x, 130.0f), TEXT_SIZE * 1.6f, FONT_ALIGN_LEFT, mode);
    font_draw_text(r, s->fixes ? "SORTED BY DISTANCE: A SPHERE BY ITS OUTLINE. FAR BODIES DRAWN WITHIN 50000"
                               : "SORTED BY THE DEPTH OF EACH CENTRE. BODIES DRAWN WHERE THEY ARE",
                   vec2(x, 180.0f), TEXT_SIZE, FONT_ALIGN_LEFT, mode);
    char text[96];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "DRAWN IN THIS ORDER: %s  %s  %s", order[0] >= 0 ? ITEM_NAMES[order[0]] : "-",
             order[1] >= 0 ? ITEM_NAMES[order[1]] : "-", order[2] >= 0 ? ITEM_NAMES[order[2]] : "-");
    font_draw_text(r, text, vec2(x, 215.0f), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT);
    snprintf(text, sizeof text, "PLANET CENTRE %.0f AWAY  DRAWN %.0f AWAY", (double)sc->distance, (double)drawn_at);
    font_draw_text(r, text, vec2(x, 250.0f), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT);
    font_draw_text(r, "FIRE: FIXES ON / OFF    W / S: FLY IN / OUT", vec2((float)GAME_WIDTH * 0.5f, 1020.0f), TEXT_SIZE,
                   FONT_ALIGN_CENTER, TEXT);
}

void lab_far_bodies_draw(const LabFarBodies *s, Renderer *r, float alpha, float time)
{
    (void)time;   /* the state has every angle */
    const FarScene sc = scene_at(s, alpha);
    View3R v;
    view3r_init_angles(&v, vec3(0.0f, 0.0f, 0.0f), 0.0f, VIEW_PITCH, 0.0f, VIEW_FOV, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
                       vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), VIEW_NEAR);
    int order[3];
    float drawn_at = 0.0f;
    draw_scene(s, r, &v, &sc, order, &drawn_at);
    draw_labels(s, r, &sc, order, drawn_at);
}

void lab_far_bodies_bot(const LabFarBodies *s, Input *in, Uint64 tick)
{
    /* In for nine seconds, out for four, and so on; the fixes turned every three seconds. */
    (void)s;
    in->axis[AXIS_MOVE_Y] = (tick % 780) < 540 ? -1.0f : 1.0f;
    in->down[ACTION_FIRE] = (tick % 180) < 3;
}
