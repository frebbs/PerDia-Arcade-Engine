/* =============================================================================
 * game/scene_draw.c: drawing the 3D scene (world_draw)
 *
 * Drawing only READS the World ('const World *'). 'alpha' (0..1) says how far
 * between the last tick and the next: everything that moves is drawn
 * between its two places, and turned between its two orientations
 * (quat_nlerp), so motion is smooth at any frame rate.
 *
 * The camera can ROLL (render3d/orient3d.h's View3R), so everything is
 * projected through it: view3r_ functions, mesh3_draw_oriented_roll, and
 * particle3_draw_roll. There is no depth buffer: the scene goes into ONE
 * list sorted far to near (render3d/painter3d.h) and is drawn in that order.
 * The station is big and the fighter flies through it, so its panels are
 * drawn with near-plane clipping (render3d/clip3d.h's view3r_line and
 * view3r_triangle): a wall that reaches past the camera keeps the part in
 * front instead of vanishing.
 * ============================================================================= */

#include "game/scene.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/flight.h"
#include "game/foes.h"
#include "game/hud.h"
#include "game/rocks.h"
#include "game/shapes.h"
#include "game/sky.h"
#include "game/station.h"
#include "render/parallax.h"
#include "render3d/clip3d.h"
#include "render3d/fog3d.h"
#include "render3d/mesh3d_oriented.h"
#include "render3d/painter3d.h"
#include "render3d/shake3d.h"

/* What each item of the far-to-near list is; 'index' says which one. */
enum { DRAW_PANEL, DRAW_HUB, DRAW_SPOKE, DRAW_FOE, DRAW_ROCK, DRAW_PICKUP, DRAW_SHOT, DRAW_BOLT, DRAW_FIGHTER, DRAW_FX };

/* The hub's faces: 4 outer walls, the top and bottom rims (4 pieces each),
 * and the dock's 4 inner walls cut into HUB_DOCK_SLICES along its length. */
enum { HUB_OUTER = 4, HUB_RIMS = 8, HUB_DOCK_SLICES = 6, HUB_FACES = HUB_OUTER + HUB_RIMS + 4 * HUB_DOCK_SLICES };

/* This frame's list: big, so in static memory; only world_draw touches it. */
static Painter3 painter;

static const Vec3 LIGHT = { 0.62f, 0.35f, -0.70f };   /* from the sun (sky.c) */
static const Color HULL_FILL   = { 0.03f, 0.07f, 0.11f, 1.0f };
static const Color HULL_LINE   = { 0.2f, 0.55f, 0.8f, 1.0f };
static const Color HULL_RIB    = { 0.35f, 0.85f, 1.0f, 1.0f };
static const Color SWARM_FILL  = { 0.35f, 0.02f, 0.15f, 1.0f };
static const Color SWARM_LINE  = { 1.0f, 0.2f, 0.5f, 1.0f };
static const Color WINDOW      = { 1.0f, 0.85f, 0.5f, 1.0f };
static const Color HUB_FILL    = { 0.04f, 0.05f, 0.08f, 1.0f };
static const Color HUB_LINE    = { 0.6f, 0.7f, 1.0f, 1.0f };
static const Color DOCK_LIGHT  = { 0.3f, 1.0f, 0.6f, 1.0f };
static const Color DOCK_WARN   = { 1.0f, 0.75f, 0.2f, 1.0f };
static const Color BOLT_COLOR  = { 1.0f, 0.3f, 0.25f, 1.0f };
static const Color CELL_HALO   = { 0.4f, 1.0f, 0.8f, 1.0f };

float scene_fog(float depth)
{
    return fog3_linear(depth, tune.fog_start, tune.fog_end, tune.fog_floor);   /* render3d/fog3d.h */
}

void scene_view(View3R *v, Vec3 eye, const Basis3 *basis)
{
    view3r_init(v, eye, basis, tune.camera_fov, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
                vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), tune.camera_near);
}

/* A line's width on the screen for something 'depth' away: thinner far off. */
static float width_at(float depth, float base)
{
    return clampf(base * tune.line_ref_depth / SDL_max(depth, 1.0f), 1.0f, base * 2.5f);
}

/* ---- the station ---------------------------------------------------------- */

/* Hull cell (u, v) as a four-cornered panel: its corners, middle and the way out. */
static void panel_corners(float spin, int u, int v, Vec3 c[4])
{
    c[0] = station_hull_point(spin, (float)u - 0.5f, (float)v - 0.5f, 0.0f);
    c[1] = station_hull_point(spin, (float)u + 0.5f, (float)v - 0.5f, 0.0f);
    c[2] = station_hull_point(spin, (float)u + 0.5f, (float)v + 0.5f, 0.0f);
    c[3] = station_hull_point(spin, (float)u - 0.5f, (float)v + 0.5f, 0.0f);
}

static void queue_panels(const View3R *v, float spin)
{
    const float half = tune.station_tube * SDL_PI_F / (float)HULL_V + tune.station_ring * SDL_PI_F / (float)HULL_U;
    for (int u = 0; u < HULL_U; u++) {
        for (int k = 0; k < HULL_V; k++) {
            const Vec3 mid = station_hull_point(spin, (float)u, (float)k, 0.0f);
            /* Back-face culling: a panel facing away from the eye is hidden by the tube's near side. */
            if (vec3_dot(station_hull_normal(spin, (float)u, (float)k), vec3_sub(v->base.eye, mid)) <= 0.0f) continue;
            if (!view3r_sphere_visible(v, mid, half, tune.fog_end * 2.0f)) continue;
            painter3_add(&painter, view3r_depth(v, mid), DRAW_PANEL, (Uint32)(u * HULL_V + k));
        }
    }
}

static void draw_panel(Renderer *r, const View3R *v, float spin, const Spread *swarm, int index, float time)
{
    const int u = index / HULL_V, k = index % HULL_V;
    Vec3 c[4];
    panel_corners(spin, u, k, c);
    const Vec3 n = station_hull_normal(spin, (float)u, (float)k);
    const float depth = view3r_depth(v, station_hull_point(spin, (float)u, (float)k, 0.0f));
    const float fog = scene_fog(depth);
    const bool taken = swarm != NULL && spread_taken(swarm, u, k);
    const float lit = 0.45f + 0.55f * clampf(vec3_dot(n, LIGHT), 0.0f, 1.0f);
    Color fill = taken ? SWARM_FILL : HULL_FILL;
    if (taken) fill = color_scale(fill, 0.8f + 0.4f * SDL_sinf(time * 5.0f + (float)(u * 7 + k)));
    fill = color_scale(fill, lit * fog);
    fill.a = 1.0f;
    view3r_triangle(r, v, c[0], c[1], c[2], fill);
    view3r_triangle(r, v, c[0], c[2], c[3], fill);
    /* Two edges per panel, so each line of the grid is drawn once; a rib every fourth cell round the ring. */
    const float wdt = width_at(depth, 1.6f);
    const Color line = taken ? SWARM_LINE : (u % 4 == 0 ? HULL_RIB : HULL_LINE);
    view3r_line(r, v, c[0], c[1], wdt, color_scale(line, fog * (taken ? 1.2f : 0.7f)));
    view3r_line(r, v, c[0], c[3], wdt * (u % 4 == 0 ? 1.6f : 1.0f), color_scale(line, fog * (taken ? 1.2f : 0.7f)));
    if (!taken && parallax_hash01((Uint32)index, 9) < 0.18f) {   /* a lit window here and there */
        Vec2 s;
        if (view3r_project(v, station_hull_point(spin, (float)u, (float)k, 0.5f), &s, NULL)) renderer_glow(r, s, width_at(depth, 5.0f), color_scale(WINDOW, fog));
    }
}

/* Hub face 'f' as four corners (in order round it) and whether it is a dock wall. */
static bool hub_face(int f, Vec3 c[4])
{
    const float h = tune.hub_half, d = tune.dock_half, y = tune.hub_height;
    static const float SX[4] = { -1, 1, 1, -1 }, SZ[4] = { -1, -1, 1, 1 };
    if (f < HUB_OUTER) {   /* the outer walls */
        const int a = f, b = (f + 1) % 4;
        c[0] = vec3(SX[a] * h, -y, SZ[a] * h);
        c[1] = vec3(SX[b] * h, -y, SZ[b] * h);
        c[2] = vec3(SX[b] * h, y, SZ[b] * h);
        c[3] = vec3(SX[a] * h, y, SZ[a] * h);
        return false;
    }
    if (f < HUB_OUTER + HUB_RIMS) {   /* the top and bottom: a frame round the dock's mouth */
        const int k = (f - HUB_OUTER) % 4, a = k, b = (k + 1) % 4;
        const float yy = (f - HUB_OUTER) < 4 ? y : -y;
        c[0] = vec3(SX[a] * h, yy, SZ[a] * h);
        c[1] = vec3(SX[b] * h, yy, SZ[b] * h);
        c[2] = vec3(SX[b] * d, yy, SZ[b] * d);
        c[3] = vec3(SX[a] * d, yy, SZ[a] * d);
        return false;
    }
    const int k = (f - HUB_OUTER - HUB_RIMS) / HUB_DOCK_SLICES, slice = (f - HUB_OUTER - HUB_RIMS) % HUB_DOCK_SLICES;
    const int a = k, b = (k + 1) % 4;
    const float y0 = -y + 2.0f * y * (float)slice / (float)HUB_DOCK_SLICES, y1 = -y + 2.0f * y * (float)(slice + 1) / (float)HUB_DOCK_SLICES;
    c[0] = vec3(SX[a] * d, y0, SZ[a] * d);
    c[1] = vec3(SX[b] * d, y0, SZ[b] * d);
    c[2] = vec3(SX[b] * d, y1, SZ[b] * d);
    c[3] = vec3(SX[a] * d, y1, SZ[a] * d);
    return true;
}

static Vec3 face_middle(const Vec3 c[4])
{
    return vec3_scale(vec3_add(vec3_add(c[0], c[1]), vec3_add(c[2], c[3])), 0.25f);
}

static void queue_hub(const View3R *v)
{
    for (int f = 0; f < HUB_FACES; f++) {
        Vec3 c[4];
        const bool dock = hub_face(f, c);
        const Vec3 mid = face_middle(c);
        /* Outer faces face out of the hub, the dock's walls face its middle line. */
        const Vec3 out = dock ? vec3(-mid.x, 0.0f, -mid.z) : (f < HUB_OUTER ? vec3(mid.x, 0.0f, mid.z) : vec3(0.0f, mid.y, 0.0f));
        if (vec3_dot(out, vec3_sub(v->base.eye, mid)) <= 0.0f) continue;
        painter3_add(&painter, view3r_depth(v, mid), DRAW_HUB, (Uint32)f);
    }
}

static void draw_hub_face(Renderer *r, const View3R *v, int f, float time)
{
    Vec3 c[4];
    const bool dock = hub_face(f, c);
    const Vec3 mid = face_middle(c);
    const float depth = SDL_max(view3r_depth(v, mid), tune.camera_near);
    const float fog = scene_fog(depth);
    Color fill = color_scale(HUB_FILL, fog * (dock ? 0.7f : 1.0f));
    fill.a = 1.0f;
    view3r_triangle(r, v, c[0], c[1], c[2], fill);
    view3r_triangle(r, v, c[0], c[2], c[3], fill);
    const float wdt = width_at(depth, 2.0f);
    for (int e = 0; e < 4; e++) view3r_line(r, v, c[e], c[(e + 1) % 4], wdt, color_scale(HUB_LINE, fog * 0.8f));
    if (!dock) return;
    /* Guide lights down the dock: a band across each slice, chasing inwards. */
    const int slice = (f - HUB_OUTER - HUB_RIMS) % HUB_DOCK_SLICES;
    const float chase = SDL_fmodf(time * 3.0f + (float)slice, (float)HUB_DOCK_SLICES) < 1.0f ? 1.8f : 0.6f;
    view3r_line(r, v, vec3_lerp(c[0], c[3], 0.5f), vec3_lerp(c[1], c[2], 0.5f), wdt * 1.5f, color_scale(DOCK_LIGHT, fog * chase));
}

/* The dock's mouths: blinking lights at their corners, and the spokes. */
static void draw_station_lights(Renderer *r, const View3R *v, float spin, float time)
{
    const float d = tune.dock_half, y = tune.hub_height;
    const bool on = SDL_fmodf(time, 1.0f) < 0.5f;
    for (int k = 0; k < 8; k++) {
        const Vec3 p = vec3((k & 1) ? d : -d, (k & 4) ? y : -y, (k & 2) ? d : -d);
        Vec2 s;
        float depth = 0.0f;
        if (view3r_project(v, p, &s, &depth)) renderer_glow(r, s, width_at(depth, 9.0f), color_scale(on ? DOCK_LIGHT : DOCK_WARN, scene_fog(depth) * 1.4f));
    }
    for (int k = 0; k < STATION_SPOKES; k++) {
        const Capsule3 sp = station_spoke(spin, k);
        const float depth = SDL_max(view3r_depth(v, vec3_lerp(sp.a, sp.b, 0.5f)), tune.camera_near);
        const Vec3 up = vec3(0.0f, sp.radius, 0.0f);
        view3r_line(r, v, vec3_add(sp.a, up), vec3_add(sp.b, up), width_at(depth, 2.0f), color_scale(HULL_RIB, scene_fog(depth) * 0.7f));
        view3r_line(r, v, vec3_sub(sp.a, up), vec3_sub(sp.b, up), width_at(depth, 2.0f), color_scale(HULL_RIB, scene_fog(depth) * 0.7f));
    }
}

void scene_draw_station(Renderer *r, const View3R *v, float spin, const Spread *swarm, float time)
{
    painter3_clear(&painter);
    queue_panels(v, spin);
    queue_hub(v);
    painter3_sort(&painter);
    for (int k = 0; k < painter.count; k++) {
        const Painter3Item *it = &painter.items[k];
        if (it->kind == DRAW_PANEL) draw_panel(r, v, spin, swarm, (int)it->index, time);
        else draw_hub_face(r, v, (int)it->index, time);
    }
    draw_station_lights(r, v, spin, time);
}

/* ---- the things that move -------------------------------------------------- */

/* A style for an oriented mesh: its palette, lit by the sun, culled if closed. */
static Mesh3OrientedStyle style_for(const Mesh3 *mesh, const Color *palette, float brightness)
{
    return (Mesh3OrientedStyle){
        .base = { .palette = palette, .line_width = 2.0f, .line_ref_depth = tune.line_ref_depth, .brightness = brightness, .light = &LIGHT, .ambient = 0.35f },
        .cull_back = shapes_closed(mesh),
        .light_one_side = shapes_closed(mesh),
    };
}

/* A foe's right, up and forward from its heading, leaning by its bank. */
static Basis3 foe_basis(const Foe *f, float alpha)
{
    Basis3 b = { .forward = vec3_normalise(vec3_lerp(f->prev_heading, f->heading, alpha), vec3(0.0f, 0.0f, 1.0f)), .up = vec3(0.0f, 1.0f, 0.0f) };
    b = basis3_orthonormalise(&b);
    const float bank = lerpf(f->prev_bank, f->bank, alpha);
    b.up = vec3_add(vec3_scale(b.up, SDL_cosf(bank)), vec3_scale(b.right, -SDL_sinf(bank)));
    return basis3_orthonormalise(&b);
}

static void draw_foe(const World *w, Renderer *r, const View3R *v, int i, float alpha)
{
    const Foe *f = &w->foes[i];
    const Vec3 pos = vec3_lerp(f->prev_pos, f->pos, alpha);
    const float fog = scene_fog(view3r_depth(v, pos));
    const Mesh3 *mesh = f->kind == FOE_BOMBER ? &BOMBER_MESH : f->kind == FOE_MINE ? &MINE_MESH : &RAIDER_MESH;
    float bright = fog * (f->flash > 0.0f ? 2.5f : 1.0f);
    Basis3 b;
    float scale = tune.raider_size;
    if (f->kind == FOE_MINE) {
        b = quat_to_basis(quat_from_axis_angle(vec3(0.3f, 1.0f, 0.2f), (w->time - GAME_TICK_DT * (1.0f - alpha)) * 1.5f));
        scale = tune.mine_size;
        if (f->armed >= 0.0f && !r->style.reduce_flashing && SDL_fmodf(f->armed, 0.16f) < 0.08f) bright *= 2.2f;   /* it blinks before it blows */
    } else {
        b = foe_basis(f, alpha);
        if (f->kind == FOE_BOMBER) scale = tune.bomber_size;
    }
    const Mesh3OrientedStyle style = style_for(mesh, shapes_foe_palette(f->kind), bright);
    mesh3_draw_oriented_roll(r, v, mesh, pos, scale, &b, &style);
}

static void draw_rock(const World *w, Renderer *r, const View3R *v, int i, float alpha)
{
    const Rock *k = &w->rocks[i];
    const Vec3 pos = vec3_lerp(k->prev_pos, k->pos, alpha);
    const Basis3 b = quat_to_basis(quat_nlerp(k->prev_q, k->q, alpha));
    const Mesh3 *mesh = shapes_rock(k->shape);
    const Mesh3OrientedStyle style = style_for(mesh, shapes_rock_palette(), scene_fog(view3r_depth(v, pos)) * (k->flash > 0.0f ? 2.0f : 1.0f));
    mesh3_draw_oriented_roll(r, v, mesh, pos, rocks_radius(k->size), &b, &style);
}

static void draw_pickup(const World *w, Renderer *r, const View3R *v, int i, float alpha)
{
    const Pickup *p = &w->pickups[i];
    const Vec3 pos = vec3_lerp(p->prev_pos, p->pos, alpha);
    const float fog = scene_fog(view3r_depth(v, pos));
    const float fade = p->life < 3.0f ? 0.4f + 0.6f * SDL_fabsf(SDL_sinf(p->life * 6.0f)) : 1.0f;   /* about to go: it flickers */
    const Basis3 b = quat_to_basis(quat_from_axis_angle(vec3(0.0f, 1.0f, 0.15f), p->spin));
    const bool cell = p->kind == PICKUP_CELL;
    const Mesh3 *mesh = cell ? &CELL_MESH : &CRATE_MESH;
    const Color *palette = cell ? shapes_cell_palette() : shapes_crate_palette(p->weapon);
    Vec2 s;
    float depth = 0.0f;
    if (view3r_project(v, pos, &s, &depth)) renderer_glow(r, s, width_at(depth, 40.0f), color_scale(cell ? CELL_HALO : palette[1], 0.5f * fog * fade));
    const Mesh3OrientedStyle style = style_for(mesh, palette, fog * fade * 1.3f);
    mesh3_draw_oriented_roll(r, v, mesh, pos, cell ? tune.cell_size : tune.crate_size, &b, &style);
}

/* A streak from where a shot was a moment ago to where it is, and a bright head. */
static void draw_streak(Renderer *r, const View3R *v, Vec3 pos, Vec3 vel, float length, float width, Color c)
{
    const Vec3 tail = vec3_sub(pos, vec3_scale(vec3_normalise(vel, vec3(0.0f, 0.0f, 1.0f)), length));
    const float depth = view3r_depth(v, pos);
    view3r_line(r, v, tail, pos, width_at(depth, width), color_scale(c, 2.2f));
    Vec2 s;
    if (view3r_project(v, pos, &s, NULL)) renderer_glow(r, s, width_at(depth, width * 3.0f), color_scale(c, 1.4f));
}

static void draw_shot(const World *w, Renderer *r, const View3R *v, int i, float alpha)
{
    const Shot *s = &w->shots[i];
    const Vec3 pos = vec3_lerp(s->prev_pos, s->pos, alpha);
    const float length = s->weapon == WEAPON_FAN ? 10.0f : s->weapon == WEAPON_FLAK ? 6.0f : 22.0f;
    draw_streak(r, v, pos, vec3_sub(s->vel, w->fighter.vel), length, s->weapon == WEAPON_FLAK ? 4.0f : 2.2f, shapes_weapon_color(s->weapon));
}

static void draw_fighter(const World *w, Renderer *r, const View3R *v, float alpha)
{
    const Fighter *f = &w->fighter;
    float lit = 1.0f;
    if (f->invuln > 0.0f) lit = r->style.reduce_flashing ? 0.5f : (SDL_fmodf(f->invuln, 0.2f) < 0.1f ? 0.3f : 1.0f);
    const Basis3 b = flight_basis_at(f, alpha);
    const Mesh3 *mesh = shapes_fighter(w->ship);
    const Mesh3OrientedStyle style = style_for(mesh, shapes_fighter_palette(w->ship), lit * (f->hit_flash > 0.0f ? 1.8f : 1.0f));
    mesh3_draw_oriented_roll(r, v, mesh, vec3_lerp(f->prev_pos, f->pos, alpha), ship_def(w->ship)->draw_scale * tune.fighter_size, &b, &style);
}

/* Everything that might show, into the list. */
static void queue_moving(const World *w, const View3R *v, float alpha)
{
    for (int i = 0; i < FOE_MAX; i++) {
        const Foe *f = &w->foes[i];
        const Vec3 p = vec3_lerp(f->prev_pos, f->pos, alpha);
        if (f->active && view3r_sphere_visible(v, p, foes_radius(f->kind) * 2.0f, tune.fog_end * 2.0f)) painter3_add(&painter, view3r_depth(v, p), DRAW_FOE, (Uint32)i);
    }
    for (int i = 0; i < ROCK_MAX; i++) {
        const Rock *k = &w->rocks[i];
        const Vec3 p = vec3_lerp(k->prev_pos, k->pos, alpha);
        if (k->active && view3r_sphere_visible(v, p, rocks_radius(k->size) * 1.3f, tune.fog_end * 2.0f)) painter3_add(&painter, view3r_depth(v, p), DRAW_ROCK, (Uint32)i);
    }
    for (int i = 0; i < PICKUP_MAX; i++) {
        const Pickup *k = &w->pickups[i];
        const Vec3 p = vec3_lerp(k->prev_pos, k->pos, alpha);
        if (k->active && view3r_sphere_visible(v, p, 20.0f, tune.fog_end * 2.0f)) painter3_add(&painter, view3r_depth(v, p), DRAW_PICKUP, (Uint32)i);
    }
    for (int i = 0; i < SHOT_MAX; i++) {
        const Shot *s = &w->shots[i];
        if (s->active) painter3_add(&painter, view3r_depth(v, s->pos), DRAW_SHOT, (Uint32)i);
    }
    for (int i = 0; i < BOLT_MAX; i++) {
        const Bolt *b = &w->bolts[i];
        if (b->active) painter3_add(&painter, view3r_depth(v, b->pos), DRAW_BOLT, (Uint32)i);
    }
    const Fighter *f = &w->fighter;
    if (f->alive && !w->cockpit) painter3_add(&painter, view3r_depth(v, vec3_lerp(f->prev_pos, f->pos, alpha)), DRAW_FIGHTER, 0);
    /* &v->base: a View3R's base gives exact depths (orient3d.h), all the painter needs. */
    particles3_add_to_painter(&w->fx, &painter, &v->base, DRAW_FX, 0.0f, alpha);
}

static void draw_item(const World *w, Renderer *r, const View3R *v, const Painter3Item *it, float alpha)
{
    const int i = (int)it->index;
    switch (it->kind) {
    case DRAW_PANEL:   draw_panel(r, v, lerpf(w->station.prev_spin, w->station.spin, alpha), &w->station.swarm, i, w->time); break;
    case DRAW_HUB:     draw_hub_face(r, v, i, w->time); break;
    case DRAW_FOE:     draw_foe(w, r, v, i, alpha); break;
    case DRAW_ROCK:    draw_rock(w, r, v, i, alpha); break;
    case DRAW_PICKUP:  draw_pickup(w, r, v, i, alpha); break;
    case DRAW_SHOT:    draw_shot(w, r, v, i, alpha); break;
    case DRAW_BOLT: {
        const Bolt *b = &w->bolts[i];
        draw_streak(r, v, vec3_lerp(b->prev_pos, b->pos, alpha), b->vel, 16.0f, 2.6f, BOLT_COLOR);
        break;
    }
    case DRAW_FIGHTER: draw_fighter(w, r, v, alpha); break;
    case DRAW_FX:      particle3_draw_roll(&w->fx, i, r, v, alpha, scene_fog); break;
    default: break;
    }
}

/* Screen shake: a small offset of the eye from the "trauma" (squared, so
 * small knocks barely move it), times the accessibility setting
 * (render3d/shake3d.h). */
static Vec3 shake(const World *w, const Basis3 *b)
{
    return shake_offset3(&w->shake, tune.shake_max, w->shake_strength, w->time, b->right, b->up);
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    (void)art;
    (void)ui_tick;
    const Basis3 basis = chase3_basis_at(&w->cam, alpha);
    View3R view;
    scene_view(&view, vec3_add(chase3_eye_at(&w->cam, alpha), shake(w, &basis)), &basis);

    sky_stars(r, &view, 1.0f, w->time);
    sky_planet(r, &view, 1.0f);
    sky_dust(r, &view, w->fighter.alive ? w->fighter.vel : vec3(0.0f, 0.0f, 0.0f));

    const float spin = lerpf(w->station.prev_spin, w->station.spin, alpha);
    painter3_clear(&painter);
    queue_panels(&view, spin);
    queue_hub(&view);
    queue_moving(w, &view, alpha);
    painter3_sort(&painter);
    for (int k = 0; k < painter.count; k++) draw_item(w, r, &view, &painter.items[k], alpha);
    draw_station_lights(r, &view, spin, w->time);
    hud_draw(w, r, &view, alpha);
}
