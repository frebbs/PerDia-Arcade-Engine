/* =============================================================================
 * game/lab_poly2d.c: the POLY2D lab (see lab_poly2d.h)
 *
 * The rules build every shape afresh each tick from a place and a turn
 * (player_shape, obstacle_shape): a Poly2 is a small value, so nothing is
 * kept but the numbers that make it. The player moves, then is pushed out
 * of each obstacle it overlaps, three rounds over (a push out of one shape
 * can put it into another). The corners that poked in are gathered before
 * the push, so the drawing can ring them.
 * ============================================================================= */

#include "game/lab_poly2d.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "physics/poly2d.h"
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: screen units, seconds and radians. */
static const float MOVE_SPEED   = 420.0f;   /* the player's speed at a full push, units a second */
static const float TURN_RATE    = 2.6f;     /* its turn at a full push, radians a second */
static const float PLAYER_SIZE  = 70.0f;    /* from its middle to a corner */
static const float POST_RADIUS  = 70.0f;    /* the round post */
static const float RAY_LENGTH   = 640.0f;   /* the nose ray's reach */
static const float GLOW_TIME    = 0.5f;     /* seconds a push's arrow fades over */
static const float PUSH_DRAW    = 14.0f;    /* the push arrows are drawn this many times their length */
static const float AREA_LEFT    = 80.0f;    /* the player stays inside this box */
static const float AREA_RIGHT   = 1840.0f;
static const float AREA_TOP     = 170.0f;
static const float AREA_BOTTOM  = 920.0f;
static const float LINE_WIDTH   = 3.0f;
static const float HELP_Y       = 972.0f;
static const float HELP_SIZE    = 22.0f;
enum { PUSH_ROUNDS = 3, PLAYER_KINDS = 3 };

/* The turning shapes: where, how big, how many corners (4 is the long
 * rectangle), how fast each turns. */
static const Vec2  SHAPE_POS[LAB_POLY2D_SHAPES]    = { { 480.0f, 380.0f }, { 1440.0f, 380.0f }, { 560.0f, 740.0f }, { 1360.0f, 740.0f } };
static const float SHAPE_SIZE[LAB_POLY2D_SHAPES]   = { 150.0f, 170.0f, 140.0f, 150.0f };
static const int   SHAPE_SIDES[LAB_POLY2D_SHAPES]  = { 3, 4, 5, 8 };
static const float SHAPE_SPIN[LAB_POLY2D_SHAPES]   = { 0.35f, -0.25f, 0.5f, -0.15f };
static const Vec2  POST_POS = { 960.0f, 330.0f };
static const Vec2  PLAYER_START = { 960.0f, 600.0f };

/* Colours: art direction, so they stay in code. */
static const Color SHAPE_COLOR[LAB_POLY2D_OBSTACLES] = {
    { 1.0f, 0.35f, 0.75f, 1.0f }, { 1.0f, 0.8f, 0.3f, 1.0f }, { 0.45f, 1.0f, 0.5f, 1.0f }, { 0.6f, 0.5f, 1.0f, 1.0f },
    { 1.0f, 0.55f, 0.25f, 1.0f },
};
static const Color PLAYER_COLOR  = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color PUSH_COLOR    = { 1.0f, 1.0f, 1.0f, 1.0f };
static const Color CONTACT_COLOR = { 1.0f, 0.3f, 0.3f, 1.0f };
static const Color RAY_COLOR     = { 0.4f, 0.75f, 1.0f, 0.7f };
static const Color HELP          = { 0.55f, 0.7f, 0.85f, 1.0f };

/* The player's shape at a place and turn: a square, a triangle pointing
 * along the turn, or a hexagon. */
static void shape_at(int kind, Vec2 pos, float angle, Poly2 *out)
{
    if (kind == 1) {
        poly2_triangle(out, pos, angle, PLAYER_SIZE, PLAYER_SIZE * 0.6f, PLAYER_SIZE * 0.65f);
    } else if (kind == 2) {
        poly2_regular(out, pos, PLAYER_SIZE * 0.85f, 6, angle);
    } else {
        const float half = PLAYER_SIZE * 0.70710678f;   /* corners on the circle of PLAYER_SIZE */
        poly2_rect(out, pos, angle, vec2(half, half));
    }
}

static void player_shape(const LabPoly2d *s, Poly2 *out)
{
    shape_at(s->kind, s->pos, s->angle, out);
}

/* Turning shape i at its turn 'spin'; shape 1 is a long rectangle. */
static void obstacle_at(int i, float spin, Poly2 *out)
{
    if (SHAPE_SIDES[i] == 4) {
        poly2_rect(out, SHAPE_POS[i], spin, vec2(SHAPE_SIZE[i], SHAPE_SIZE[i] * 0.35f));
    } else {
        poly2_regular(out, SHAPE_POS[i], SHAPE_SIZE[i], SHAPE_SIDES[i], spin);
    }
}

static void obstacle_shape(const LabPoly2d *s, int i, Poly2 *out)
{
    obstacle_at(i, s->spin[i], out);
}

/* Keeps an angle and its last tick's value within one turn, together. */
static void wrap_turn(float *now, float *prev)
{
    const float turn = 2.0f * SDL_PI_F;
    if (*now > turn)  { *now -= turn; *prev -= turn; }
    if (*now < -turn) { *now += turn; *prev += turn; }
}

void lab_poly2d_start(LabPoly2d *s, Uint64 seed)
{
    (void)seed;   /* no randomness: the shapes are laid out by hand */
    s->pos = s->prev_pos = PLAYER_START;
    for (int i = 0; i < LAB_POLY2D_SHAPES; i++) s->spin[i] = s->prev_spin[i] = 0.4f * (float)i;
    s->hover = -1;
    s->ray_hit = -1;
}

/* Adds a contact point, while there is room. */
static void add_contact(LabPoly2d *s, Vec2 p)
{
    if (s->contact_count < LAB_POLY2D_CONTACTS) s->contacts[s->contact_count++] = p;
}

/* The corners poking in, before any push: the player's inside each
 * obstacle and each obstacle's inside the player; for the post, the
 * player's corners within its radius. */
static void gather_contacts(LabPoly2d *s)
{
    s->contact_count = 0;
    Poly2 me;
    player_shape(s, &me);
    for (int i = 0; i < LAB_POLY2D_SHAPES; i++) {
        Poly2 other;
        obstacle_shape(s, i, &other);
        Vec2 found[POLY2_POINTS_MAX];   /* a local array: room for every corner of one shape */
        const int a = SDL_min(poly2_points_inside(&me, &other, found, POLY2_POINTS_MAX), POLY2_POINTS_MAX);
        for (int k = 0; k < a; k++) add_contact(s, found[k]);
        const int b = SDL_min(poly2_points_inside(&other, &me, found, POLY2_POINTS_MAX), POLY2_POINTS_MAX);
        for (int k = 0; k < b; k++) add_contact(s, found[k]);
    }
    for (int k = 0; k < me.count; k++) {
        if (vec2_length(vec2_sub(me.points[k], POST_POS)) < POST_RADIUS) add_contact(s, me.points[k]);
    }
}

/* Pushes the player out of everything it overlaps. Returns the bits of the
 * obstacles that pushed it; s->push[i] is the sum of obstacle i's pushes. */
static Uint32 push_out(LabPoly2d *s)
{
    Uint32 touching = 0;
    for (int i = 0; i < LAB_POLY2D_OBSTACLES; i++) s->push[i] = vec2(0.0f, 0.0f);
    for (int round = 0; round < PUSH_ROUNDS; round++) {
        for (int i = 0; i < LAB_POLY2D_SHAPES; i++) {
            Poly2 me, other;
            player_shape(s, &me);
            obstacle_shape(s, i, &other);
            Vec2 push;
            if (poly2_overlap(&me, &other, &push)) {
                s->pos = vec2_add(s->pos, push);
                s->push[i] = vec2_add(s->push[i], push);
                touching |= 1u << i;
            }
        }
        Poly2 me;
        player_shape(s, &me);
        Vec2 post_push;   /* moves the post out of the player: the player moves the opposite way */
        if (poly2_circle(&me, POST_POS, POST_RADIUS, &post_push)) {
            const Vec2 push = vec2_scale(post_push, -1.0f);
            s->pos = vec2_add(s->pos, push);
            s->push[LAB_POLY2D_SHAPES] = vec2_add(s->push[LAB_POLY2D_SHAPES], push);
            touching |= 1u << LAB_POLY2D_SHAPES;
        }
    }
    return touching;
}

/* Where the segment from + d * u (u in 0..1) first meets the post's
 * circle, or -1: the smaller root of |from + d u - c|^2 = r^2, a quadratic
 * in u. Only the lab's own post needs it; the shapes use poly2_ray. */
static float ray_post(Vec2 from, Vec2 d)
{
    const Vec2 m = vec2_sub(from, POST_POS);
    const float a = vec2_dot(d, d), b = vec2_dot(m, d), c = vec2_dot(m, m) - POST_RADIUS * POST_RADIUS;
    const float disc = b * b - a * c;
    if (a <= 0.0f || disc < 0.0f) return -1.0f;
    const float u = (-b - SDL_sqrtf(disc)) / a;
    return (u >= 0.0f && u <= 1.0f) ? u : -1.0f;
}

/* The ray from the player's nose along its turn: the nearest shape (or the post) it enters. */
static void cast_ray(LabPoly2d *s)
{
    const Vec2 dir = vec2_rotate(vec2(1.0f, 0.0f), s->angle);
    const Vec2 from = vec2_add(s->pos, vec2_scale(dir, PLAYER_SIZE));
    const Vec2 to = vec2_add(from, vec2_scale(dir, RAY_LENGTH));
    s->ray_hit = -1;
    s->ray_t = 1.0f;
    s->ray_normal = vec2(0.0f, 0.0f);
    for (int i = 0; i < LAB_POLY2D_SHAPES; i++) {
        Poly2 other;
        obstacle_shape(s, i, &other);
        float t = 1.0f;
        Vec2 n;
        if (poly2_ray(&other, from, to, &t, &n) && t < s->ray_t) {
            s->ray_hit = i;
            s->ray_t = t;
            s->ray_normal = n;
        }
    }
    const float u = ray_post(from, vec2_sub(to, from));
    if (u >= 0.0f && u < s->ray_t) {
        s->ray_hit = LAB_POLY2D_SHAPES;
        s->ray_t = u;
        s->ray_normal = vec2_normalise(vec2_sub(vec2_lerp(from, to, u), POST_POS), vec2(1.0f, 0.0f));
    }
}

/* The shape under the pointer: an obstacle, the player's own, or none. */
static int shape_under(const LabPoly2d *s, Vec2 p)
{
    Poly2 shape;
    player_shape(s, &shape);
    if (poly2_contains(&shape, p)) return LAB_POLY2D_OBSTACLES;
    for (int i = 0; i < LAB_POLY2D_SHAPES; i++) {
        obstacle_shape(s, i, &shape);
        if (poly2_contains(&shape, p)) return i;
    }
    if (vec2_length(vec2_sub(p, POST_POS)) <= POST_RADIUS) return LAB_POLY2D_SHAPES;
    return -1;
}

void lab_poly2d_update(LabPoly2d *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_pos = s->pos;
    s->prev_angle = s->angle;
    for (int i = 0; i < LAB_POLY2D_SHAPES; i++) {
        s->prev_spin[i] = s->spin[i];
        s->spin[i] += SHAPE_SPIN[i] * t->dt;
        wrap_turn(&s->spin[i], &s->prev_spin[i]);
    }
    if (input_pressed(in, ACTION_FIRE)) {
        s->kind = (s->kind + 1) % PLAYER_KINDS;
        lab_emit(t, EVT_LAB_PING, s->kind, s->pos.x);
    }

    /* Move and turn (MOVE_Y is -1 for W: up the screen). */
    s->pos.x = clampf(s->pos.x + in->move_x * MOVE_SPEED * t->dt, AREA_LEFT, AREA_RIGHT);
    s->pos.y = clampf(s->pos.y + in->move_y * MOVE_SPEED * t->dt, AREA_TOP, AREA_BOTTOM);
    s->angle += in->axis[AXIS_LOOK_X] * TURN_RATE * t->dt;
    wrap_turn(&s->angle, &s->prev_angle);

    gather_contacts(s);
    const Uint32 touching = push_out(s);
    s->pos.x = clampf(s->pos.x, AREA_LEFT, AREA_RIGHT);
    s->pos.y = clampf(s->pos.y, AREA_TOP, AREA_BOTTOM);
    for (int i = 0; i < LAB_POLY2D_OBSTACLES; i++) {
        const Uint32 bit = 1u << i;
        if ((touching & bit) != 0 && (s->touching & bit) == 0) {
            s->bumps++;
            lab_emit(t, EVT_LAB_PING, i, s->pos.x);   /* a sound as a contact begins */
        }
        s->push_glow[i] = (touching & bit) != 0 ? 1.0f : SDL_max(0.0f, s->push_glow[i] - t->dt / GLOW_TIME);
    }
    s->touching = touching;

    cast_ray(s);
    s->mouse = vec2(in->mouse_x, in->mouse_y);
    s->hover = shape_under(s, s->mouse);
}

/* A shape's outline, with a faint fill (a fan of triangles from its first
 * corner: a convex shape needs nothing more) when it is lit. */
static void draw_poly(Renderer *r, const Poly2 *p, Color c, float brightness, bool lit)
{
    if (lit) {
        const Color fill = color_with_alpha(c, 0.22f);
        for (int k = 1; k + 1 < p->count; k++) renderer_triangle(r, p->points[0], p->points[k], p->points[k + 1], fill);
    }
    neon_poly(r, p->points, p->count, vec2(0.0f, 0.0f), LINE_WIDTH * (lit ? 1.6f : 1.0f), color_scale(c, brightness));
}

/* An arrow from 'from' along 'v'. */
static void draw_arrow(Renderer *r, Vec2 from, Vec2 v, Color c)
{
    const Vec2 to = vec2_add(from, v);
    neon_line(r, from, to, LINE_WIDTH, c);
    const Vec2 back = vec2_scale(vec2_normalise(v, vec2(1.0f, 0.0f)), -16.0f);
    neon_line(r, to, vec2_add(to, vec2_rotate(back, 0.5f)), LINE_WIDTH, c);
    neon_line(r, to, vec2_add(to, vec2_rotate(back, -0.5f)), LINE_WIDTH, c);
}

/* The obstacles, each lit by the pointer or brighter while it pushes. */
static void draw_obstacles(const LabPoly2d *s, Renderer *r, float alpha)
{
    for (int i = 0; i < LAB_POLY2D_SHAPES; i++) {
        Poly2 p;
        obstacle_at(i, lerpf(s->prev_spin[i], s->spin[i], alpha), &p);
        draw_poly(r, &p, SHAPE_COLOR[i], 0.8f + s->push_glow[i], s->hover == i);
    }
    const Color post = SHAPE_COLOR[LAB_POLY2D_SHAPES];
    const bool lit = s->hover == LAB_POLY2D_SHAPES;
    neon_ring(r, POST_POS, POST_RADIUS, 40, LINE_WIDTH * (lit ? 1.6f : 1.0f), color_scale(post, 0.8f + s->push_glow[LAB_POLY2D_SHAPES]));
    if (lit) neon_ring(r, POST_POS, POST_RADIUS * 0.6f, 32, LINE_WIDTH, color_scale(post, 0.5f));
}

void lab_poly2d_draw(const LabPoly2d *s, Renderer *r, float alpha, float time)
{
    (void)time;
    draw_obstacles(s, r, alpha);
    const Vec2 pos = vec2_lerp(s->prev_pos, s->pos, alpha);
    const float angle = lerpf(s->prev_angle, s->angle, alpha);
    Poly2 me;
    shape_at(s->kind, pos, angle, &me);

    /* The nose ray, cut short where it enters a shape, and that edge's normal. */
    const Vec2 dir = vec2_rotate(vec2(1.0f, 0.0f), angle);
    const Vec2 from = vec2_add(pos, vec2_scale(dir, PLAYER_SIZE));
    const Vec2 end = vec2_add(from, vec2_scale(dir, RAY_LENGTH * s->ray_t));
    neon_dashed_line(r, from, end, 2.0f, RAY_COLOR, 14.0f, 10.0f);
    if (s->ray_hit >= 0) {
        neon_ring(r, end, 7.0f, 12, 2.0f, SHAPE_COLOR[s->ray_hit]);
        neon_line(r, end, vec2_add(end, vec2_scale(s->ray_normal, 50.0f)), 2.0f, SHAPE_COLOR[s->ray_hit]);
    }

    draw_poly(r, &me, PLAYER_COLOR, 1.2f, s->hover == LAB_POLY2D_OBSTACLES);

    /* Each push, drawn PUSH_DRAW times its length from the player's middle. */
    for (int i = 0; i < LAB_POLY2D_OBSTACLES; i++) {
        if (s->push_glow[i] <= 0.0f || vec2_length(s->push[i]) <= 0.0f) continue;
        draw_arrow(r, pos, vec2_scale(s->push[i], PUSH_DRAW), color_scale(PUSH_COLOR, s->push_glow[i]));
    }
    for (int k = 0; k < s->contact_count; k++) neon_ring(r, s->contacts[k], 9.0f, 12, 2.5f, CONTACT_COLOR);

    /* The pointer: a small cross. */
    neon_line(r, vec2(s->mouse.x - 12.0f, s->mouse.y), vec2(s->mouse.x + 12.0f, s->mouse.y), 2.0f, HELP);
    neon_line(r, vec2(s->mouse.x, s->mouse.y - 12.0f), vec2(s->mouse.x, s->mouse.y + 12.0f), 2.0f, HELP);

    char text[128];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "MOVE: SLIDE  LOOK: TURN  FIRE: NEXT SHAPE  POINTER: LIGHTS A SHAPE  CONTACTS %d", s->bumps);
    font_draw_text(r, text, vec2(960.0f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
}

void lab_poly2d_bot(const LabPoly2d *s, Input *in, Uint64 tick)
{
    /* Heads for one obstacle after another (the post too), every 3 s. */
    const int target = (int)((tick / 180) % LAB_POLY2D_OBSTACLES);
    const Vec2 goal = target < LAB_POLY2D_SHAPES ? SHAPE_POS[target] : POST_POS;
    const Vec2 dir = vec2_normalise(vec2_sub(goal, s->pos), vec2(0.0f, 0.0f));
    in->axis[AXIS_MOVE_X] = dir.x;
    in->axis[AXIS_MOVE_Y] = dir.y;
    in->axis[AXIS_LOOK_X] = ((tick / 100) % 3 == 0) ? -0.6f : 0.8f;
    in->down[ACTION_FIRE] = (tick % 400) == 399;
    /* The pointer sweeps a slow loop over the shapes. */
    const float u = (float)tick * 0.011f;
    in->mouse_x = 960.0f + 560.0f * SDL_cosf(u);
    in->mouse_y = 590.0f + 220.0f * SDL_sinf(u * 1.3f);
}
