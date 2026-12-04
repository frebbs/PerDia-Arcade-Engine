/* =============================================================================
 * game/lab_dvec3.c: the DVEC3 lab (see lab_dvec3.h)
 *
 * The rules (start, update) keep every place in doubles: the markers, the
 * camera, the floating origin, which follows the camera each tick. Only
 * the drawing turns places into floats, through one function (to_view)
 * that does it one of the two ways the lab compares. Everything else, the
 * View3, the lines, the clipping, is the engine's ordinary float 3D.
 * ============================================================================= */

#include "game/lab_dvec3.h"

#include <math.h>    /* nextafterf: the gap from one float to the next */
#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "render/font.h"
#include "render3d/clip3d.h"
#include "render3d/math3d.h"
#include "render3d/view3d.h"

/* The lab's numbers: metres, seconds and radians. */
static const double CENTRE_X     = 1.0e9 + 0.31;   /* the scene's middle: a billion metres out, with odd fractions */
static const double CENTRE_Y     = 0.6e9 + 0.72;
static const double CENTRE_Z     = -0.8e9 + 0.18;
static const double RING_RADIUS  = 1200.0;   /* the ring of 16 markers */
static const double INNER_RADIUS = 450.0;    /* the six pillars inside it */
static const double START_BACK   = 2600.0;   /* the camera starts this far south of the middle */
static const double START_UP     = 180.0;
static const double REACH        = 1000.0;   /* the floating origin's reach */
static const float  FLY_SPEED    = 520.0f;   /* metres a second at a full push */
static const float  WHEEL_PUSH   = 60.0f;    /* metres a wheel notch moves the camera */
static const float  TURN_RATE    = 1.3f;     /* radians a second at a full push of the arrows */
static const float  PITCH_LIMIT  = 1.3f;
static const float  IDLE_AFTER   = 0.6f;     /* seconds with no flying key before the autopilot takes over */
static const float  AUTO_SPEED   = 240.0f;   /* the autopilot's sideways speed round the scene */
static const float  AUTO_TURN    = 0.9f;     /* how fast it turns to face the middle, radians a second */
static const float  AUTO_PULL    = 0.25f;    /* how hard it pulls back to its circle (a share of the error a second) */
static const float  FLASH_TIME   = 0.5f;
static const float  VIEW_FOV     = 1.25f;    /* across the whole screen, radians */
static const float  VIEW_NEAR    = 1.0f;
static const float  GRID_HALF    = 2000.0f;  /* the floor grid: -2000 .. 2000 m round the middle */
static const float  GRID_STEP    = 400.0f;
static const float  GRID_DOWN    = 260.0f;   /* how far below the middle it lies */
static const float  LINE_WIDTH   = 2.5f;
static const float  LABEL_Y      = 140.0f;
static const float  LABEL_SIZE   = 34.0f;
static const float  READOUT_Y    = 880.0f;
static const float  READOUT_SIZE = 22.0f;

/* Colours: art direction, so they stay in code. */
static const Color RING_COLOR   = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color INNER_COLOR  = { 1.0f, 0.35f, 0.85f, 1.0f };
static const Color BEACON_COLOR = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color GRID_COLOR   = { 0.12f, 0.25f, 0.5f, 1.0f };
static const Color STEADY_COLOR = { 0.45f, 1.0f, 0.55f, 1.0f };
static const Color SNAP_COLOR   = { 1.0f, 0.55f, 0.25f, 1.0f };
static const Color HELP_COLOR   = { 0.55f, 0.7f, 0.85f, 1.0f };

/* The markers in the order start places them: 16 on the ring, 6 pillars, the beacon. */
enum { RING_COUNT = 16, INNER_COUNT = 6, BEACON = RING_COUNT + INNER_COUNT };

static DVec3 centre(void)
{
    return dvec3(CENTRE_X, CENTRE_Y, CENTRE_Z);
}

/* Half a marker's size along each axis, in metres: ring cubes of two sizes,
 * thin pillars, a tall beacon. Sizes near the 64 m float grid, so the
 * FLOATS drawing visibly squashes and swells them. */
static DVec3 marker_half(int i)
{
    if (i < RING_COUNT) return (i % 2 == 0) ? dvec3(40.0, 40.0, 40.0) : dvec3(22.0, 22.0, 22.0);
    if (i < BEACON) return dvec3(12.0, 70.0, 12.0);
    return dvec3(16.0, 240.0, 16.0);
}

static Color marker_color(int i)
{
    if (i < RING_COUNT) return RING_COLOR;
    return i < BEACON ? INNER_COLOR : BEACON_COLOR;
}

static void place_camera(LabDvec3 *s)
{
    s->cam = s->prev_cam = dvec3_add(centre(), dvec3(0.0, START_UP, -START_BACK));
    s->yaw = s->prev_yaw = 0.0f;
    s->pitch = s->prev_pitch = 0.05f;
}

void lab_dvec3_start(LabDvec3 *s, Uint64 seed)
{
    (void)seed;   /* the scene is fixed */
    const DVec3 c = centre();
    for (int i = 0; i < RING_COUNT; i++) {
        const double a = 2.0 * SDL_PI_D * (double)i / RING_COUNT;
        s->markers[i] = dvec3_add(c, dvec3(SDL_sin(a) * RING_RADIUS, (i % 4) * 30.0, SDL_cos(a) * RING_RADIUS));
    }
    for (int i = 0; i < INNER_COUNT; i++) {
        const double a = 2.0 * SDL_PI_D * ((double)i + 0.5) / INNER_COUNT;
        s->markers[RING_COUNT + i] = dvec3_add(c, dvec3(SDL_sin(a) * INNER_RADIUS, (i % 2) ? 60.0 : -60.0, SDL_cos(a) * INNER_RADIUS));
    }
    s->markers[BEACON] = c;
    place_camera(s);
    dvec3_origin_init(&s->origin, s->cam, REACH);
}

/* Keeps the heading within half a turn of zero, moving the last tick's with it. */
static void wrap_yaw(LabDvec3 *s)
{
    if (s->yaw > SDL_PI_F)  { s->yaw -= 2.0f * SDL_PI_F; s->prev_yaw -= 2.0f * SDL_PI_F; }
    if (s->yaw < -SDL_PI_F) { s->yaw += 2.0f * SDL_PI_F; s->prev_yaw += 2.0f * SDL_PI_F; }
}

/* The camera's forward (with its pitch) and its right (level), as doubles. */
static DVec3 cam_forward(float yaw, float pitch)
{
    return dvec3((double)(SDL_sinf(yaw) * SDL_cosf(pitch)), (double)-SDL_sinf(pitch), (double)(SDL_cosf(yaw) * SDL_cosf(pitch)));
}

static DVec3 cam_right(float yaw)
{
    return dvec3((double)SDL_cosf(yaw), 0.0, (double)-SDL_sinf(yaw));
}

/* Left alone: turn to face the middle, slide sideways round it, and ease
 * back to the starting distance. Returns how far to move this tick. */
static DVec3 autopilot(LabDvec3 *s, float dt)
{
    const DVec3 to = dvec3_sub(centre(), s->cam);   /* small: both are doubles */
    const double flat = SDL_sqrt(to.x * to.x + to.z * to.z);
    const float want_yaw = (float)SDL_atan2(to.x, to.z);
    const float want_pitch = (float)SDL_atan2(-to.y, flat);
    s->yaw += SDL_clamp(angle_delta(s->yaw, want_yaw), -AUTO_TURN * dt, AUTO_TURN * dt);
    s->pitch += SDL_clamp(want_pitch - s->pitch, -AUTO_TURN * dt, AUTO_TURN * dt);
    const double pull = (flat - START_BACK) * (double)(AUTO_PULL * dt);
    const DVec3 in = dvec3_normalise(dvec3(to.x, 0.0, to.z), dvec3(0.0, 0.0, 1.0));
    return dvec3_add(dvec3_scale(cam_right(s->yaw), (double)(AUTO_SPEED * dt)), dvec3_scale(in, pull));
}

void lab_dvec3_update(LabDvec3 *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_cam = s->cam;
    s->prev_yaw = s->yaw;
    s->prev_pitch = s->pitch;
    s->flash = SDL_max(0.0f, s->flash - t->dt / FLASH_TIME);

    if (input_pressed(in, ACTION_FIRE)) {
        s->floats = !s->floats;
        s->toggles++;
        s->flash = 1.0f;
        lab_emit(t, EVT_LAB_PING, s->floats, (float)GAME_WIDTH * 0.5f);
    }
    if (input_pressed(in, ACTION_ALT)) {
        place_camera(s);   /* a jump: the drawing does not blend across it */
        (void)dvec3_origin_follow(&s->origin, s->cam, NULL);
        return;
    }

    const float look_x = in->axis[AXIS_LOOK_X], look_y = in->axis[AXIS_LOOK_Y];
    const bool held = in->move_x != 0.0f || in->move_y != 0.0f || look_x != 0.0f || look_y != 0.0f || in->wheel != 0.0f;
    s->idle = held ? 0.0f : s->idle + t->dt;

    DVec3 move;
    if (s->idle > IDLE_AFTER) {
        move = autopilot(s, t->dt);
    } else {
        s->yaw += look_x * TURN_RATE * t->dt;
        s->pitch = SDL_clamp(s->pitch + look_y * TURN_RATE * t->dt, -PITCH_LIMIT, PITCH_LIMIT);   /* DOWN arrow: +1, looks down */
        const double ahead = (double)(-in->move_y * FLY_SPEED * t->dt + in->wheel * WHEEL_PUSH);   /* W: move_y is -1 */
        const double side = (double)(in->move_x * FLY_SPEED * t->dt);
        move = dvec3_add(dvec3_scale(cam_forward(s->yaw, s->pitch), ahead), dvec3_scale(cam_right(s->yaw), side));
    }
    wrap_yaw(s);
    s->cam = dvec3_add(s->cam, move);
    /* The floating origin follows the camera: past its reach it jumps to it. */
    (void)dvec3_origin_follow(&s->origin, s->cam, NULL);
}

/* ---- Drawing ------------------------------------------------------------- */

/* A world place as the float a View3 is given, one of the two ways. */
static Vec3 to_view(const LabDvec3 *s, DVec3 p)
{
    return s->floats ? dvec3_to_vec3(p) : dvec3_origin_local(&s->origin, p);
}

/* A box's twelve edges, its corners made floats one by one (as a game's
 * mesh would be placed by its middle, each corner snaps on its own). */
static void draw_box(Renderer *r, const LabDvec3 *s, const View3 *v, DVec3 mid, DVec3 half, Color c)
{
    Vec3 k[8];
    for (int i = 0; i < 8; i++) {
        const DVec3 d = dvec3((i & 1) ? half.x : -half.x, (i & 2) ? half.y : -half.y, (i & 4) ? half.z : -half.z);
        k[i] = to_view(s, dvec3_add(mid, d));
    }
    static const int EDGES[12][2] = {
        { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 },
    };
    for (int e = 0; e < 12; e++) (void)view3_line(r, v, k[EDGES[e][0]], k[EDGES[e][1]], LINE_WIDTH, c);
}

/* The floor: lines every GRID_STEP metres, below the middle. */
static void draw_grid(Renderer *r, const LabDvec3 *s, const View3 *v)
{
    const DVec3 c = centre();
    const double y = c.y - (double)GRID_DOWN, h = (double)GRID_HALF;
    const int lines = (int)SDL_floorf((2.0f * GRID_HALF + 1.0f) / GRID_STEP);   /* an int counter: no float drift */
    for (int i = 0; i <= lines; i++) {
        const double d = (double)(-GRID_HALF + (float)i * GRID_STEP);
        (void)view3_line(r, v, to_view(s, dvec3(c.x + d, y, c.z - h)), to_view(s, dvec3(c.x + d, y, c.z + h)), LINE_WIDTH * 0.6f, GRID_COLOR);
        (void)view3_line(r, v, to_view(s, dvec3(c.x - h, y, c.z + d)), to_view(s, dvec3(c.x + h, y, c.z + d)), LINE_WIDTH * 0.6f, GRID_COLOR);
    }
}

/* The words: which way it is drawn, where the camera is, the origin. */
static void draw_readouts(const LabDvec3 *s, Renderer *r, DVec3 cam)
{
    char text[160];   /* snprintf never writes past 'sizeof text' bytes */
    const float mid = (float)GAME_WIDTH * 0.5f;
    const Color label = s->floats ? SNAP_COLOR : STEADY_COLOR;
    const float out = (float)SDL_max(SDL_fabs(cam.x), SDL_max(SDL_fabs(cam.y), SDL_fabs(cam.z)));
    const float gap = nextafterf(out, INFINITY) - out;   /* from one float to the next out here */
    if (s->floats) {
        snprintf(text, sizeof text, "PLAIN FLOATS: EVERY PLACE ROUNDS TO %.0f M", (double)gap);
    } else {
        snprintf(text, sizeof text, "DOUBLES RELATIVE TO A FLOATING ORIGIN: STEADY");
    }
    font_draw_text(r, text, vec2(mid, LABEL_Y), LABEL_SIZE, FONT_ALIGN_CENTER, color_scale(label, 1.0f + s->flash));
    snprintf(text, sizeof text, "CAMERA  X %.3f  Y %.3f  Z %.3f M", cam.x, cam.y, cam.z);
    font_draw_text(r, text, vec2(mid, READOUT_Y), READOUT_SIZE, FONT_ALIGN_CENTER, HELP_COLOR);
    const Vec3 eye = dvec3_origin_local(&s->origin, cam);
    snprintf(text, sizeof text, "ORIGIN REBASES %u  REACH %.0f M  EYE FROM ORIGIN %.1f M", (unsigned)s->origin.rebases,
             s->origin.reach, (double)vec3_length(eye));
    font_draw_text(r, text, vec2(mid, READOUT_Y + 36.0f), READOUT_SIZE, FONT_ALIGN_CENTER, HELP_COLOR);
    font_draw_text(r, "FIRE: FLOATS / DOUBLES   WASD: FLY   ARROWS: TURN   WHEEL: PUSH   ALT: START", vec2(mid, READOUT_Y + 90.0f),
                   READOUT_SIZE, FONT_ALIGN_CENTER, HELP_COLOR);
}

void lab_dvec3_draw(const LabDvec3 *s, Renderer *r, float alpha, float time)
{
    (void)time;
    /* The camera between two ticks, blended in doubles; the eye fed to the
     * view goes through to_view like everything else. */
    const DVec3 cam = dvec3_lerp(s->prev_cam, s->cam, (double)alpha);
    const float yaw = s->prev_yaw + angle_delta(s->prev_yaw, s->yaw) * alpha;
    const float pitch = s->prev_pitch + (s->pitch - s->prev_pitch) * alpha;
    View3 v;
    view3_init(&v, to_view(s, cam), yaw, pitch, VIEW_FOV, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
               vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), VIEW_NEAR);
    draw_grid(r, s, &v);
    for (int i = 0; i < LAB_DVEC3_MARKERS; i++) draw_box(r, s, &v, s->markers[i], marker_half(i), marker_color(i));
    draw_readouts(s, r, cam);
}

void lab_dvec3_bot(const LabDvec3 *s, Input *in, Uint64 tick)
{
    (void)s;   /* a fixed script: the autopilot takes the rests */
    in->down[ACTION_FIRE] = (tick % 180) == 90;   /* a switch every three seconds, half way through each */
    const Uint64 phase = (tick / 120) % 5;
    if (phase == 0) {          /* forward, turning right */
        in->axis[AXIS_MOVE_Y] = -1.0f;
        in->axis[AXIS_LOOK_X] = 0.35f;
    } else if (phase == 2) {   /* forward, nosing up then down */
        in->axis[AXIS_MOVE_Y] = -0.8f;
        in->axis[AXIS_LOOK_Y] = ((tick / 60) % 2 == 0) ? -0.15f : 0.15f;
    } else if (phase == 3) {   /* sideways and a little back */
        in->axis[AXIS_MOVE_X] = -0.9f;
        in->axis[AXIS_MOVE_Y] = 0.3f;
    }                          /* phases 1 and 4: hands off, the autopilot flies */
}
