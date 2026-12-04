/* =============================================================================
 * game/flight.c: the fighter's controls and motion (see flight.h)
 * ============================================================================= */

#include "game/flight.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "game/station.h"

static const Color EXHAUST = { 0.35f, 0.8f, 1.0f, 1.0f };
static const Color BURNER  = { 1.0f, 0.55f, 0.2f, 1.0f };

Basis3 flight_basis(const Fighter *f)
{
    return quat_to_basis(f->q);
}

Basis3 flight_basis_at(const Fighter *f, float alpha)
{
    return quat_to_basis(quat_nlerp(f->prev_q, f->q, alpha));
}

Vec3 flight_muzzle(const World *w, int side)
{
    const Fighter *f = &w->fighter;
    const Basis3 b = flight_basis(f);
    const float s = ship_def(w->ship)->draw_scale * tune.fighter_size;
    const float across = (side == 0 ? -1.0f : 1.0f) * s * 1.4f;
    return vec3_add(f->pos, vec3_add(vec3_scale(b.right, across), vec3_scale(b.forward, s * 1.2f)));
}

Chase3Offset flight_camera_offset(const World *w)
{
    const float s = ship_def(w->ship)->draw_scale * tune.fighter_size;
    if (w->cockpit) return (Chase3Offset){ .up = s * 0.45f, .forward = s * 0.4f };
    return (Chase3Offset){ .up = tune.camera_up, .forward = -tune.camera_back };
}

void flight_spawn(World *w, float invuln)
{
    Fighter *f = &w->fighter;
    SDL_memset(f, 0, sizeof *f);
    f->pos = f->prev_pos = vec3(0.0f, tune.spawn_height, -tune.spawn_distance);
    f->q = f->prev_q = quat_identity();   /* facing north: at the station */
    f->shield = ship_def(w->ship)->shield;
    f->boost = 1.0f;
    f->alive = true;
    f->invuln = invuln;
    chase3_place(&w->cam, f->q, f->pos, flight_camera_offset(w));
}

/* The turns of this tick, in radians: yaw right, pitch down, roll right. */
static Vec3 turns(const World *w, const Input *in, float dt)
{
    const float turn = ship_def(w->ship)->turn;
    const float mouse = tune.mouse_turn * w->mouse_speed;
    const float invert = w->invert_pitch ? -1.0f : 1.0f;
    const float yaw = (in->mouse_dx * mouse + in->axis[AXIS_LOOK_X] * tune.turn_rate * dt) * turn;
    const float pitch = (in->mouse_dy * mouse + in->axis[AXIS_LOOK_Y] * tune.turn_rate * dt) * turn * invert;
    const float roll = in->axis[AXIS_ROLL] * tune.roll_rate * turn * dt;
    const float most = tune.turn_max * dt;   /* a flick of the mouse turns no faster than this */
    return vec3(clampf(yaw, -most, most), clampf(pitch, -most, most), roll);
}

static void steer(Fighter *f, Vec3 t)
{
    /* Each turn about the fighter's OWN axis: multiplied on the right
     * (render3d/orient3d.h). Rolling right is a negative turn about +z. */
    Quat q = f->q;
    q = quat_mul(q, quat_from_axis_angle(vec3(0.0f, 1.0f, 0.0f), t.x));
    q = quat_mul(q, quat_from_axis_angle(vec3(1.0f, 0.0f, 0.0f), t.y));
    q = quat_mul(q, quat_from_axis_angle(vec3(0.0f, 0.0f, 1.0f), -t.z));
    f->q = quat_normalise(q);   /* once a tick: the length never drifts */
}

/* Thrust, slide, brake and the afterburner: the fighter's acceleration. */
static Vec3 push(World *w, const Input *in, const Basis3 *b, float dt, float *top)
{
    Fighter *f = &w->fighter;
    const ShipDef *def = ship_def(w->ship);
    /* A trigger gives part of a push (input_amount); the keys and the stick
     * come through the MOVE_Y axis (-1 = thrust). The stronger one counts. */
    const float thrust = SDL_max(input_amount(in, ACTION_THRUST), clampf(-in->axis[AXIS_MOVE_Y], 0.0f, 1.0f));
    const float brake = SDL_max(input_amount(in, ACTION_BRAKE), clampf(in->axis[AXIS_MOVE_Y], 0.0f, 1.0f));
    const bool was = f->boosting;
    f->boosting = input_down(in, ACTION_BOOST) && f->boost > 0.0f;
    if (f->boosting && !was) world_emit(w, EVT_BOOST_STARTED, 0, f->pos);
    f->boost = clampf(f->boost + (f->boosting ? -tune.boost_drain : tune.boost_recharge) * dt, 0.0f, 1.0f);
    f->throttle = f->boosting ? 1.0f : thrust;
    *top = def->top_speed * (f->boosting ? tune.boost_speed : 1.0f);
    Vec3 acc = vec3_scale(b->forward, def->thrust * (f->boosting ? tune.boost_thrust : thrust));
    acc = vec3_add(acc, vec3_scale(b->right, def->thrust * tune.slide_share * in->axis[AXIS_MOVE_X]));
    /* Drag, more with the brake on: a share of the speed lost each second. */
    const float drag = tune.space_drag + tune.brake_drag * brake;
    f->vel = vec3_scale(f->vel, SDL_max(0.0f, 1.0f - drag * dt));
    return acc;
}

void flight_update(World *w, const Input *in, float dt)
{
    Fighter *f = &w->fighter;
    f->prev_pos = f->pos;
    f->prev_q = f->q;
    if (!f->alive) {
        f->dead_time += dt;
        return;
    }
    if (f->invuln > 0.0f) f->invuln -= dt;
    if (f->hit_flash > 0.0f) f->hit_flash -= dt;
    if (f->fire_cooldown > 0.0f) f->fire_cooldown -= dt;
    steer(f, turns(w, in, dt));
    const Basis3 b = flight_basis(f);
    float top = 0.0f;
    const Vec3 acc = push(w, in, &b, dt, &top);
    f->vel = vec3_add(f->vel, vec3_scale(acc, dt));
    const float speed = vec3_length(f->vel);
    if (speed > top) f->vel = vec3_scale(f->vel, top / speed);   /* never faster than the top speed */
    f->pos = vec3_add(f->pos, vec3_scale(f->vel, dt));

    /* The station: slide along it; a hard knock costs shield. */
    const float into = station_push(&w->station, &f->pos, &f->vel, ship_def(w->ship)->radius);
    if (into > tune.crash_speed) world_hurt_fighter(w, SDL_min((into - tune.crash_speed) * tune.crash_damage, tune.crash_damage_max), FOE_KIND_COUNT);
    f->in_dock = station_in_dock(f->pos);
    /* The patrol edge: beyond it a gentle pull home. */
    const float out = vec3_length(f->pos);
    f->outside = out > tune.patrol_radius;
    if (f->outside) f->vel = vec3_sub(f->vel, vec3_scale(f->pos, tune.patrol_pull * dt / out));

    if (f->shield_wait > 0.0f) f->shield_wait -= dt;
    else f->shield = SDL_min(ship_def(w->ship)->shield, f->shield + tune.shield_recharge * dt);

    /* The engine's glow, out of the tail: brighter and longer with more
     * thrust. Each glow keeps most of the fighter's own speed, so the trail
     * stays close behind it instead of being strung out across space. */
    const float s = ship_def(w->ship)->draw_scale * tune.fighter_size;
    Particle3 *g = particle3_spawn(&w->fx, PARTICLE3_GLOW, vec3_add(f->pos, vec3_scale(b.forward, -s * 1.9f)));
    if (g != NULL) {
        const float k = SDL_max(0.2f, f->throttle);
        g->vel = vec3_add(vec3_scale(f->vel, 0.85f), vec3_scale(b.forward, -tune.exhaust_speed * k));
        g->color = color_scale(f->boosting ? BURNER : EXHAUST, 1.0f + k);
        g->size = s * (0.15f + 0.15f * k);
        g->life = 0.12f + 0.18f * k;
        g->drag = 1.0f;
    }
}

void flight_camera(World *w, float dt)
{
    chase3_begin_tick(&w->cam);
    const Fighter *f = &w->fighter;
    if (!f->alive) return;   /* it stays where it was, looking at the wreck */
    /* CHASE eases after the fighter's turn (render3d/chase3d.h); the cockpit is rigid. */
    chase3_follow(&w->cam, f->q, f->pos, flight_camera_offset(w), tune.camera_follow, w->cockpit, dt);
}
