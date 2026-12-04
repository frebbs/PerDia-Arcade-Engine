/* =============================================================================
 * game/lab_routes.c: the ROUTES lab (see lab_routes.h)
 *
 * The world is the screen's ground plane: a Vec3 (x, 0, z) is drawn at the
 * screen point (x, z), so the routes' numbers are screen units and the
 * speeds screen units a second. Each tick: the player moves; every mover's
 * distance from it goes into route_lod_update, which says who is near; a
 * mover that changed is handed over (route_to_near / route_to_far); then
 * each is moved, near ones steered, far ones exactly along the line.
 * ============================================================================= */

#include "game/lab_routes.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "core/rng.h"
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: screen units, seconds. */
static const float PLAYER_SPEED  = 420.0f;   /* the player's speed at a full push */
static const float PLAYER_RADIUS = 18.0f;
static const float FIELD_LEFT    = 60.0f;    /* where the player may go (below the header strip) */
static const float FIELD_RIGHT   = 1860.0f;
static const float FIELD_TOP     = 140.0f;
static const float FIELD_BOTTOM  = 1010.0f;
static const float NEAR_DIST     = 230.0f;   /* a mover closer than this becomes near ... */
static const float FAR_DIST      = 290.0f;   /* ... and further than this far again */
static const int   NEAR_BUDGET   = 10;       /* at most this many flown at once */
static const float MOVER_SIZE    = 13.0f;    /* from a mover's middle to its nose */
static const float LINE_WIDTH    = 2.5f;
static const float TEXT_SIZE     = 22.0f;
static const float TEXT_TOP      = 112.0f;   /* the counts' line */
static const float HELP_Y        = 1040.0f;  /* the help line */

/* How a near mover is flown: its speed is set per mover. */
static const RouteSteer STEER = {
    .speed = 0.0f, .turn_rate = 7.0f, .arrive_dist = 14.0f, .lookahead = 40.0f, .arrive_rate = 1.2f, .min_speed = 24.0f, .speed_ease = 2.5f,
};

/* One route as the lab builds it: its points, loop or not, a wait at
 * every point (0: none), how many movers and their speeds. */
typedef struct RouteSpec {
    const Vec3 *points;
    int   count;
    bool  loop;
    float wait;           /* seconds at every point (the diamond's stops) */
    int   movers;
    float speed_min, speed_max;
} RouteSpec;

static const Vec3 RING[] = {
    { 200, 0, 200 }, { 960, 0, 170 }, { 1720, 0, 200 }, { 1790, 0, 575 },
    { 1720, 0, 950 }, { 960, 0, 985 }, { 200, 0, 950 }, { 130, 0, 575 },
};
static const Vec3 DIAMOND[] = { { 1180, 0, 300 }, { 1560, 0, 575 }, { 1180, 0, 860 }, { 800, 0, 575 } };
static const Vec3 ZIGZAG[] = {
    { 260, 0, 330 }, { 560, 0, 520 }, { 860, 0, 330 }, { 1200, 0, 470 }, { 1500, 0, 330 }, { 1690, 0, 470 },
};
static const Vec3 LOOP[] = { { 300, 0, 640 }, { 600, 0, 500 }, { 760, 0, 780 }, { 480, 0, 880 } };

static const RouteSpec SPECS[LAB_ROUTES_ROUTES] = {
    { RING,    8, true,  0.0f,      14, 170.0f, 230.0f },
    { DIAMOND, 4, true,  1.5f,       8, 110.0f, 150.0f },
    { ZIGZAG,  6, false, 0.0f,       8,  90.0f, 140.0f },
    { LOOP,    4, true,  0.0f,      10, 120.0f, 160.0f },
};

/* Colours: art direction, so they stay in code. Far movers and their route
 * share a cool colour; near ones are hot. */
static const Color ROUTE_COLORS[LAB_ROUTES_ROUTES] = {
    { 0.3f, 0.8f, 1.0f, 1.0f }, { 0.5f, 1.0f, 0.55f, 1.0f }, { 0.75f, 0.55f, 1.0f, 1.0f }, { 1.0f, 0.45f, 0.8f, 1.0f },
};
static const Color NEAR_COLOR   = { 1.0f, 0.55f, 0.2f, 1.0f };
static const Color PLAYER_COLOR = { 1.0f, 0.95f, 0.4f, 1.0f };
static const Color TEXT_COLOR   = { 0.55f, 0.7f, 0.85f, 1.0f };

static Vec2 ground_to_screen(Vec3 p)
{
    return vec2(p.x, p.z);
}

/* Puts mover 'm' on its route at the place (and as the body) its follower gives. */
static void place_from_follower(LabRoutesMover *m, const Route *rt)
{
    m->pos = route_follower_pos(rt, &m->follow);
    m->prev_pos = m->pos;
    m->vel = route_follower_vel(rt, &m->follow, m->speed);
}

void lab_routes_start(LabRoutes *s, Uint64 seed)
{
    Rng rng;   /* a local generator: start may draw from its own, seeded from 'seed' */
    rng_seed(&rng, seed, 7u);
    int next = 0;
    for (int r = 0; r < LAB_ROUTES_ROUTES; r++) {
        const RouteSpec *spec = &SPECS[r];
        Route *rt = &s->routes[r];
        route_init(rt, spec->points, spec->count, spec->loop);
        for (int i = 0; i < spec->count && spec->wait > 0.0f; i++) {
            route_set_wait(rt, i, spec->wait);
        }
        /* Its movers spread evenly along it, each a little apart in speed. */
        for (int k = 0; k < spec->movers && next < LAB_ROUTES_MOVERS; k++, next++) {
            LabRoutesMover *m = &s->movers[next];
            m->route = r;
            m->speed = rng_float_range(&rng, spec->speed_min, spec->speed_max);
            route_follower_start(rt, &m->follow, 0, 0.0f);
            route_far_advance(rt, &m->follow, rt->length * (float)k / (float)spec->movers);
            place_from_follower(m, rt);
        }
    }
    s->lod = route_lod_make(NEAR_DIST, FAR_DIST, NEAR_BUDGET);
    s->player = vec3(960.0f, 0.0f, 575.0f);
    s->prev_player = s->player;
    s->show_routes = 1;
}

/* The player: MOVE pushes it, kept on the field. */
static void move_player(LabRoutes *s, const Input *in, float dt)
{
    s->prev_player = s->player;
    s->player.x = SDL_clamp(s->player.x + in->move_x * PLAYER_SPEED * dt, FIELD_LEFT, FIELD_RIGHT);
    s->player.z = SDL_clamp(s->player.z + in->move_y * PLAYER_SPEED * dt, FIELD_TOP, FIELD_BOTTOM);
}

/* One mover for one tick: the handover if its mode changed, then the move. */
static void move_mover(LabRoutes *s, LabRoutesMover *m, bool near, float dt)
{
    const Route *rt = &s->routes[m->route];
    m->prev_pos = m->pos;
    if (near && !m->near) {
        route_to_near(rt, &m->follow, m->speed, &m->pos, &m->vel);
        s->to_near++;
        m->handovers++;
    } else if (!near && m->near) {
        s->max_snap = SDL_max(s->max_snap, route_to_far(rt, &m->follow, m->pos));
        s->to_far++;
        m->handovers++;
    }
    m->near = near ? 1 : 0;
    if (m->near) {
        RouteSteer steer = STEER;
        steer.speed = m->speed;
        route_near_update(rt, &m->follow, &steer, &m->pos, &m->vel, dt);
    } else {
        route_far_update(rt, &m->follow, m->speed, dt);
        m->pos = route_follower_pos(rt, &m->follow);
        m->vel = route_follower_vel(rt, &m->follow, m->speed);
    }
    /* A one-way mover at its end (settled, if flown) starts again at the beginning. */
    if (m->follow.done && vec3_length(m->vel) == 0.0f) {
        route_follower_start(rt, &m->follow, 0, 0.0f);
        place_from_follower(m, rt);
        if (m->near) {
            route_to_near(rt, &m->follow, m->speed, &m->pos, &m->vel);
        }
        s->restarts++;
    }
}

void lab_routes_update(LabRoutes *s, const LabTick *t)
{
    move_player(s, t->in, t->dt);
    if (input_pressed(t->in, ACTION_FIRE)) {
        s->show_routes = !s->show_routes;
        lab_emit(t, EVT_LAB_PING, s->show_routes, s->player.x);
    }
    /* Who is near: the distances and last tick's modes in, this tick's out. */
    float dist[LAB_ROUTES_MOVERS];
    bool near[LAB_ROUTES_MOVERS];
    for (int i = 0; i < LAB_ROUTES_MOVERS; i++) {
        dist[i] = vec3_length(vec3_sub(s->movers[i].pos, s->player));
        near[i] = s->movers[i].near != 0;
    }
    route_lod_update(&s->lod, dist, near, LAB_ROUTES_MOVERS);
    s->most_near = SDL_max(s->most_near, s->lod.near_count);
    s->refused_ticks += s->lod.refused > 0 ? 1 : 0;
    for (int i = 0; i < LAB_ROUTES_MOVERS; i++) {
        move_mover(s, &s->movers[i], near[i], t->dt);
    }
}

/* ---- drawing ---------------------------------------------------------------- */

static void draw_routes(const LabRoutes *s, Renderer *r)
{
    for (int k = 0; k < LAB_ROUTES_ROUTES; k++) {
        const Route *rt = &s->routes[k];
        const Color c = color_scale(ROUTE_COLORS[k], 0.35f);
        for (int i = 0; i < route_segment_count(rt); i++) {
            neon_dashed_line(r, ground_to_screen(rt->points[i]), ground_to_screen(rt->points[route_next_point(rt, i)]), 1.5f, c, 14.0f, 8.0f);
        }
        for (int i = 0; i < rt->count; i++) {
            const Vec2 at = ground_to_screen(rt->points[i]);
            if (rt->wait[i] > 0.0f) {
                neon_ngon(r, at, 12.0f, 4, SDL_PI_F * 0.25f, 2.0f, color_scale(ROUTE_COLORS[k], 0.8f));   /* a stop */
            } else {
                neon_ring(r, at, 4.0f, 8, 1.5f, c);
            }
        }
    }
}

/* A mover: a dart pointing the way it goes; a near one hot, with a line to
 * the waypoint it steers for. */
static void draw_mover(const LabRoutes *s, const LabRoutesMover *m, Renderer *r, float alpha)
{
    const Route *rt = &s->routes[m->route];
    const Vec3 p = vec3_lerp(m->prev_pos, m->pos, alpha);
    const Vec3 fwd = vec3_normalise(m->vel, route_segment_dir(rt, m->follow.segment));
    const Vec2 f = vec2(fwd.x, fwd.z);
    const Vec2 side = vec2(-f.y, f.x);
    const Vec2 at = ground_to_screen(p);
    const Vec2 dart[3] = {
        vec2_add(at, vec2_scale(f, MOVER_SIZE)),
        vec2_add(at, vec2_add(vec2_scale(f, -MOVER_SIZE * 0.7f), vec2_scale(side, MOVER_SIZE * 0.6f))),
        vec2_add(at, vec2_add(vec2_scale(f, -MOVER_SIZE * 0.7f), vec2_scale(side, -MOVER_SIZE * 0.6f))),
    };
    const Color c = m->near ? NEAR_COLOR : ROUTE_COLORS[m->route];
    neon_poly(r, dart, 3, vec2(0.0f, 0.0f), LINE_WIDTH, c);
    if (m->near) {
        const int goal = m->follow.wait_left > 0.0 ? m->follow.segment : route_next_point(rt, m->follow.segment);
        neon_line(r, at, ground_to_screen(rt->points[goal]), 1.0f, color_scale(NEAR_COLOR, 0.3f));
    }
}

void lab_routes_draw(const LabRoutes *s, Renderer *r, float alpha, float time)
{
    (void)time;
    if (s->show_routes) {
        draw_routes(s, r);
    }
    const Vec2 player = ground_to_screen(vec3_lerp(s->prev_player, s->player, alpha));
    neon_ring(r, player, NEAR_DIST, 72, 1.5f, color_scale(NEAR_COLOR, 0.45f));
    neon_ring(r, player, FAR_DIST, 72, 1.0f, color_scale(NEAR_COLOR, 0.2f));
    for (int i = 0; i < LAB_ROUTES_MOVERS; i++) {
        draw_mover(s, &s->movers[i], r, alpha);
    }
    neon_ring(r, player, PLAYER_RADIUS, 24, LINE_WIDTH * 1.5f, PLAYER_COLOR);

    char text[128];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "NEAR %d/%d   REFUSED %d   TO NEAR %d   TO FAR %d   SNAP %.1f",
             s->lod.near_count, s->lod.budget, s->lod.refused, s->to_near, s->to_far, (double)s->max_snap);
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, TEXT_TOP), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT_COLOR);
    font_draw_text(r, "MOVE: THE PLAYER   FIRE: ROUTES ON/OFF   HOT: STEERED NEAR   COOL: FAR BY TIME",
                   vec2((float)GAME_WIDTH * 0.5f, HELP_Y), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT_COLOR);
}

void lab_routes_bot(const LabRoutes *s, Input *in, Uint64 tick)
{
    /* The player chases a point on a long figure through the field. */
    const float t = (float)tick;
    const float gx = 960.0f + 720.0f * SDL_sinf(t * 0.0061f);
    const float gz = 575.0f + 330.0f * SDL_sinf(t * 0.0113f + 0.7f);
    in->axis[AXIS_MOVE_X] = SDL_clamp((gx - s->player.x) / 80.0f, -1.0f, 1.0f);
    in->axis[AXIS_MOVE_Y] = SDL_clamp((gz - s->player.z) / 80.0f, -1.0f, 1.0f);
    in->down[ACTION_FIRE] = (tick % 900) >= 700 && (tick % 900) < 703;   /* the routes off for a while, then on */
}
