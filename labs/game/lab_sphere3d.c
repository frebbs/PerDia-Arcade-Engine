/* =============================================================================
 * game/lab_sphere3d.c: the SPHERES lab (see lab_sphere3d.h)
 *
 * The rules (start, update) only move numbers: the camera's turn, tilt and
 * distance, the light's angle, the surfaces' turn. The drawing builds a
 * rolling camera (View3R) that looks at the giant from that turn and
 * distance, puts the four spheres in order far to near (no depth buffer:
 * what is drawn last covers), and draws each as
 *     its rings' back half, the lit sphere, its rings' front half
 * with render3d/sphere3d.h. Each sphere is lit from the light's place, so
 * the four show different phases at once.
 * ============================================================================= */

#include "game/lab_sphere3d.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "render/font.h"
#include "render/neon.h"
#include "render3d/orient3d.h"
#include "render3d/sky3d.h"
#include "render3d/sphere3d.h"

/* The lab's numbers: world units, seconds and radians. */
static const float TURN_RATE   = 1.4f;    /* the camera's turn at a full push, radians a second */
static const float PITCH_MAX   = 1.45f;   /* it looks at most this far down (or up) */
static const float ZOOM_RATE   = 0.12f;   /* a wheel notch changes the distance by this share */
static const float KEY_ZOOM    = 1.2f;    /* W / S: the share a second */
static const float DIST_MIN    = 3.25f;   /* just over the giant's surface: drawn close by */
static const float DIST_MAX    = 48.0f;
static const float DIST_START  = 22.0f;
static const float LIGHT_RATE  = 0.25f;   /* the light's orbit, radians a second */
static const float LIGHT_STEP  = SDL_PI_F * 0.25f;   /* FIRE: an eighth of a turn */
static const float LIGHT_ORBIT = 34.0f;   /* its distance from the giant */
static const float LIGHT_RISE  = 9.0f;    /* how far above the rings' plane it swings */
static const float SPIN_RATE   = 0.08f;   /* the surfaces' turn, radians a second */
static const float VIEW_FOV    = 1.2f;
static const float VIEW_NEAR   = 0.02f;
static const float LOOK_UP_FROM = 1.5f;   /* nearer than this many radii above the giant, the gaze rises */
static const float HELP_Y      = 1010.0f;
static const float HELP_SIZE   = 22.0f;

/* The four spheres: where, how big. Their looks are in body_style. */
enum { BODY_COUNT = 4, BODY_GIANT = 0 };
static const Vec3  BODY_AT[BODY_COUNT]     = { { 0.0f, 0.0f, 0.0f }, { -10.0f, 1.5f, 5.0f }, { 9.0f, -1.5f, -6.0f }, { 4.0f, 3.0f, 11.0f } };
static const float BODY_RADIUS[BODY_COUNT] = { 3.0f, 1.1f, 1.7f, 0.8f };

/* Colours: art direction, so they stay in code. */
static const Color LIGHT_COLOR = { 1.0f, 0.9f, 0.6f, 1.0f };
static const Color HELP        = { 0.55f, 0.7f, 0.85f, 1.0f };
static const char *const SEEN_NAMES[] = { "UNSEEN", "DISC", "NEAR", "INSIDE" };

/* Keeps an angle and its last tick's value within a turn, moved together. */
static void wrap_turn(float *now, float *prev)
{
    const float turn = 2.0f * SDL_PI_F;
    if (*now > turn)  { *now -= turn; *prev -= turn; }
    if (*now < -turn) { *now += turn; *prev += turn; }
}

static float blend(float prev, float now, float alpha)
{
    return prev + (now - prev) * alpha;
}

void lab_sphere3d_start(LabSphere3d *s, Uint64 seed)
{
    (void)seed;   /* no randomness here */
    s->yaw = s->prev_yaw = 0.5f;
    s->pitch = s->prev_pitch = 0.3f;
    s->dist = s->prev_dist = DIST_START;
    s->light = s->prev_light = -0.6f;
}

void lab_sphere3d_update(LabSphere3d *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_yaw = s->yaw;
    s->prev_pitch = s->pitch;
    s->prev_dist = s->dist;
    s->prev_light = s->light;
    s->prev_turn = s->turn;

    /* The arrows (or A / D) turn round the giant; up / down tilt. */
    const float turn_x = in->axis[AXIS_LOOK_X] + in->move_x;
    s->yaw += turn_x * TURN_RATE * t->dt;
    s->pitch = SDL_clamp(s->pitch + in->axis[AXIS_LOOK_Y] * TURN_RATE * t->dt, -PITCH_MAX, PITCH_MAX);
    /* The wheel (and W / S: move_y is -1 for W) zooms, by a share of the distance. */
    const float zoom = in->wheel * ZOOM_RATE - in->move_y * KEY_ZOOM * t->dt;
    s->dist = SDL_clamp(s->dist * SDL_expf(-zoom), DIST_MIN, DIST_MAX);

    s->light += LIGHT_RATE * t->dt;
    if (input_pressed(in, ACTION_FIRE)) {
        s->light += LIGHT_STEP;
        s->prev_light = s->light;   /* a jump, not a sweep */
        s->moves++;
        lab_emit(t, EVT_LAB_PING, s->moves, (float)GAME_WIDTH * 0.5f);
    }
    s->turn += SPIN_RATE * t->dt;
    wrap_turn(&s->yaw, &s->prev_yaw);
    wrap_turn(&s->light, &s->prev_light);
    wrap_turn(&s->turn, &s->prev_turn);
}

/* Sphere i's look, its surface turned 'turn'. */
static Sphere3Style body_style(int i, float turn)
{
    Sphere3Style st = sphere3_style_default();
    st.turn = turn * (float)(i + 1);
    switch (i) {
    case BODY_GIANT:   /* a banded giant, tilted */
        st.night = (Color){ 0.04f, 0.03f, 0.02f, 1.0f };
        st.day = (Color){ 0.55f, 0.4f, 0.22f, 1.0f };
        st.line = (Color){ 1.6f, 1.2f, 0.6f, 1.0f };
        st.bands = 10;
        st.band_wave = 0.05f;
        st.band_colors[0] = (Color){ 1.0f, 0.8f, 0.5f, 1.0f };
        st.band_colors[1] = (Color){ 0.7f, 0.45f, 0.25f, 1.0f };
        st.rim = (Color){ 1.0f, 0.8f, 0.5f, 1.0f };
        st.atmosphere = 0.4f;
        st.pole = vec3(0.35f, 1.0f, 0.1f);
        break;
    case 1:            /* a bare rock: a hard terminator, two steps */
        st.night = (Color){ 0.02f, 0.02f, 0.02f, 1.0f };
        st.day = (Color){ 0.45f, 0.45f, 0.48f, 1.0f };
        st.line = (Color){ 1.0f, 1.0f, 1.1f, 1.0f };
        st.steps = 2;
        st.softness = 0.0f;
        st.atmosphere = 0.0f;
        break;
    case 2:            /* a blue world in thick air: a soft terminator */
        st.softness = 0.8f;
        st.steps = 4;
        st.atmosphere = 1.0f;
        st.bands = 4;
        st.band_wave = 0.12f;
        break;
    default:           /* molten: glowing bands, as bright at night */
        st.night = (Color){ 0.08f, 0.01f, 0.0f, 1.0f };
        st.day = (Color){ 0.5f, 0.12f, 0.04f, 1.0f };
        st.line = (Color){ 2.0f, 0.6f, 0.2f, 1.0f };
        st.bands = 6;
        st.band_wave = 0.2f;
        st.band_colors[0] = (Color){ 2.0f, 0.7f, 0.2f, 1.0f };
        st.band_colors[1] = (Color){ 1.6f, 0.3f, 0.1f, 1.0f };
        st.glow = 1.0f;
        st.atmosphere = 0.2f;
        st.rim = (Color){ 1.0f, 0.4f, 0.1f, 1.0f };
        break;
    }
    return st;
}

/* The camera, blended between two ticks: it sits 'dist' from the giant's
 * centre and looks at it; close by it raises its gaze towards the horizon
 * (the edge of the giant is asin(R / dist) off the centre), so the
 * close-up shows the ground meeting the sky, not only ground. */
static void make_view(const LabSphere3d *s, float alpha, View3R *v)
{
    const float yaw = blend(s->prev_yaw, s->yaw, alpha), pitch = blend(s->prev_pitch, s->pitch, alpha);
    const float dist = blend(s->prev_dist, s->dist, alpha);
    const Basis3 at = basis3_from_yaw_pitch_roll(yaw, pitch, 0.0f);
    const Vec3 eye = vec3_scale(at.forward, -dist);
    const float R = BODY_RADIUS[BODY_GIANT];
    const float close = SDL_clamp(1.0f - (dist - R) / (LOOK_UP_FROM * R), 0.0f, 1.0f);
    const float look_up = SDL_asinf(SDL_min(R / dist, 1.0f)) * close * close * (3.0f - 2.0f * close);
    const Basis3 b = basis3_from_yaw_pitch_roll(yaw, pitch - look_up, 0.0f);
    const Vec2 screen = vec2((float)GAME_WIDTH, (float)GAME_HEIGHT);
    view3r_init(v, eye, &b, VIEW_FOV, screen, vec2(screen.x * 0.5f, screen.y * 0.5f), VIEW_NEAR);
}

void lab_sphere3d_draw(const LabSphere3d *s, Renderer *r, float alpha, float time)
{
    View3R v;
    make_view(s, alpha, &v);
    const Sky3Stars stars = sky3_stars_default(400.0f);
    sky3_draw_stars(r, &v, &stars, 0.8f, time);

    const float la = blend(s->prev_light, s->light, alpha);
    const Vec3 light = vec3(LIGHT_ORBIT * SDL_cosf(la), LIGHT_RISE * SDL_sinf(la * 0.5f), LIGHT_ORBIT * SDL_sinf(la));
    Vec2 at;
    if (view3r_project(&v, light, &at, NULL)) {   /* the light: far beyond the spheres, drawn first */
        renderer_glow(r, at, 70.0f, color_with_alpha(LIGHT_COLOR, 0.5f));
        neon_ring(r, at, 10.0f, 16, 3.0f, color_scale(LIGHT_COLOR, NEON_INTENSITY));
    }

    /* Far to near: an insertion sort of four indices by distance from the eye. */
    int order[BODY_COUNT];
    float far[BODY_COUNT];
    for (int i = 0; i < BODY_COUNT; i++) {
        far[i] = vec3_length(vec3_sub(BODY_AT[i], v.base.eye));
        int k = i;
        while (k > 0 && far[order[k - 1]] < far[i]) {
            order[k] = order[k - 1];
            k--;
        }
        order[k] = i;
    }
    const float turn = blend(s->prev_turn, s->turn, alpha);
    Sphere3Proj giant;
    SDL_zero(giant);
    for (int j = 0; j < BODY_COUNT; j++) {
        const int i = order[j];
        const Sphere3Style st = body_style(i, turn);
        const Vec3 to_light = vec3_sub(light, BODY_AT[i]);
        if (i != BODY_GIANT) {
            sphere3_draw_lit(r, &v, BODY_AT[i], BODY_RADIUS[i], to_light, &st, NULL);
            continue;
        }
        Sphere3Rings rings = sphere3_rings_default();
        rings.pole = st.pole;   /* in the giant's own equator */
        sphere3_draw_rings_back(r, &v, BODY_AT[i], BODY_RADIUS[i], to_light, &rings);
        sphere3_draw_lit(r, &v, BODY_AT[i], BODY_RADIUS[i], to_light, &st, &giant);
        sphere3_draw_rings_front(r, &v, BODY_AT[i], BODY_RADIUS[i], to_light, &rings);
    }

    char text[96];   /* snprintf never writes past 'sizeof text' bytes */
    snprintf(text, sizeof text, "ARROWS: TURN   WHEEL: ZOOM   FIRE: MOVE THE LIGHT  %d   GIANT: %s",
             s->moves, SEEN_NAMES[giant.seen]);
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
}

void lab_sphere3d_bot(const LabSphere3d *s, Input *in, Uint64 tick)
{
    in->axis[AXIS_LOOK_X] = ((tick / 400) % 2 == 0) ? 0.6f : -0.4f;           /* round, and back a little */
    in->axis[AXIS_LOOK_Y] = ((tick / 90) % 4 == 1) ? 0.8f : (((tick / 90) % 4 == 3) ? -0.8f : 0.0f);
    /* Half of every ten seconds zooming all the way in (the giant close
     * by), the other half back out to where it started. */
    const Uint64 phase = tick % 600;
    if (phase >= 60 && phase < 300 && s->dist > DIST_MIN) in->wheel = 0.12f;
    else if (phase >= 300 && s->dist < DIST_START) in->wheel = -0.12f;
    in->down[ACTION_FIRE] = (tick % 150) < 3;
}
