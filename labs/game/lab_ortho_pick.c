/* =============================================================================
 * game/lab_ortho_pick.c: the ORTHO PICK lab (see lab_ortho_pick.h)
 *
 * One camera function, make_view, builds the view from the state; update
 * uses it to pick (the pointer's ray, render3d/pick3d.h) and draw uses it,
 * blended between two ticks, to draw. Both projections look at the same
 * point and show the same height of the world there ('zoom'): the
 * perspective camera stands at the distance where its field of view spans
 * that height, the orthographic one stands well back (its distance changes
 * nothing on the screen, only what is in front of its near plane).
 *
 * The pillars are boxes drawn face by face: a face is drawn when it turns
 * towards the camera (towards the eye in perspective, against the view's
 * direction in an orthographic view), so a box needs no sorting of its own;
 * the boxes are drawn far to near, by the depth of their middles.
 * ============================================================================= */

#include "game/lab_ortho_pick.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "physics/collide3d.h"
#include "render/font.h"
#include "render/neon.h"
#include "render3d/clip3d.h"
#include "render3d/pick3d.h"
#include "render3d/view3d.h"

/* The lab's numbers: world units (metres), screen units, seconds, radians. */
static const float VIEW_FOV     = 0.9f;     /* the perspective view's field across the screen's width */
static const float VIEW_NEAR    = 0.5f;
static const float ORTHO_BACK   = 45.0f;    /* how far back the orthographic eye stands from the point looked at */
static const float VIEW_MID_Y   = 560.0f;   /* the view's middle on the screen (below the header strip) */
static const float TURN_RATE    = 1.4f;     /* the arrows' turn, radians a second */
static const float TILT_RATE    = 0.9f;
static const float TILT_MIN     = 0.25f;    /* the tilt's range: from nearly level ... */
static const float TILT_MAX     = 1.5f;     /* ... to nearly straight down */
static const float ZOOM_START   = 11.0f;
static const float ZOOM_MIN     = 3.0f;
static const float ZOOM_MAX     = 20.0f;
static const float ZOOM_STEP    = 0.12f;    /* a wheel notch: the zoom times e^(-+this) */
static const float PAN_RATE     = 8.0f;     /* MOVE slides the point looked at, metres a second */
static const float PAN_LIMIT    = 8.0f;
static const float PICK_RADIUS  = 60.0f;    /* screen units: the nearest pillar top within this is hovered */
static const float FLASH_TIME   = 0.5f;
static const float TILE         = 2.0f;     /* the grid's squares */
static const int   GRID_HALF    = 5;        /* squares from the middle to an edge */
static const float PILLAR_HALF  = 0.55f;    /* half a pillar's width */
static const float RING_RADIUS  = 0.6f;     /* the ground marker */
static const float LINE_WIDTH   = 2.5f;
static const float TEXT_SIZE    = 24.0f;

/* The board: where each pillar stands and how high it is. */
typedef struct Pillar {
    float x, z, height;
} Pillar;
static const Pillar PILLARS[] = {
    { -7.0f, -7.0f, 2.0f }, { -3.0f, -7.0f, 4.5f }, { 3.0f, -7.0f, 1.0f },  { 7.0f, -5.0f, 3.0f },
    { -7.0f, -1.0f, 5.5f }, { -3.0f, -3.0f, 1.5f }, { 1.0f, -1.0f, 3.5f },  { 5.0f, 1.0f, 6.0f },
    { -5.0f, 3.0f, 2.5f },  { -1.0f, 5.0f, 4.0f },  { 3.0f, 5.0f, 1.0f },   { 7.0f, 7.0f, 2.0f },
    { -7.0f, 7.0f, 3.0f },  { 1.0f, 3.0f, 1.0f },
};
enum { PILLAR_COUNT = sizeof PILLARS / sizeof PILLARS[0] };   /* bytes of the table / bytes of one entry */

/* Colours: art direction, so they stay in code. */
static const Color GRID_COLOR   = { 0.15f, 0.35f, 0.55f, 1.0f };
static const Color EDGE_COLOR   = { 0.3f, 0.7f, 1.0f, 1.0f };
static const Color PILLAR_COLOR = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HOVER_COLOR  = { 1.0f, 1.0f, 1.0f, 1.0f };
static const Color PICK_COLOR   = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color RING_COLOR   = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color FACE_FILL    = { 0.03f, 0.05f, 0.12f, 1.0f };
static const Color TEXT_COLOR   = { 0.55f, 0.7f, 0.85f, 1.0f };
static const Color MODE_COLOR   = { 1.0f, 0.85f, 0.3f, 1.0f };

/* The camera for a turn, tilt, zoom and pan; 'v' is the caller's. */
static void make_view(View3 *v, float yaw, float pitch, float zoom, float pan_x, float pan_z, bool ortho)
{
    const float aspect = (float)GAME_HEIGHT / (float)GAME_WIDTH;
    const float tan_half_y = SDL_tanf(VIEW_FOV * 0.5f) * aspect;   /* the vertical field's half, as a slope */
    const float dist = ortho ? ORTHO_BACK : zoom / tan_half_y;     /* perspective: 'zoom' fills half the height there */
    const Vec3 forward = vec3(SDL_sinf(yaw) * SDL_cosf(pitch), -SDL_sinf(pitch), SDL_cosf(yaw) * SDL_cosf(pitch));
    const Vec3 eye = vec3_sub(vec3(pan_x, 0.0f, pan_z), vec3_scale(forward, dist));
    view3_init(v, eye, yaw, pitch, VIEW_FOV, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
               vec2((float)GAME_WIDTH * 0.5f, VIEW_MID_Y), VIEW_NEAR);
    if (ortho) view3_set_ortho(v, zoom);
}

static Aabb3 pillar_box(int i)
{
    const Pillar *p = &PILLARS[i];
    return aabb3_from_corners(vec3(p->x - PILLAR_HALF, 0.0f, p->z - PILLAR_HALF), vec3(p->x + PILLAR_HALF, p->height, p->z + PILLAR_HALF));
}

/* What is under the pointer: the ground point, and the pillar (the ray's
 * first box, else the top nearest the pointer on the screen). */
static void pick(LabOrthoPick *s, const View3 *v)
{
    const Ray3 ray = view3_screen_ray(v, s->pointer);
    Hit3 hit;
    s->on_ground = ray3_ground(ray, 0.0f, &hit);
    if (s->on_ground) s->ground = hit.point;
    s->hover = -1;
    s->hover_by_ray = false;
    float best_t = 0.0f;
    for (int i = 0; i < PILLAR_COUNT; i++) {
        if (ray3_aabb(ray, pillar_box(i), &hit) && (s->hover < 0 || hit.t < best_t)) {
            s->hover = i;
            best_t = hit.t;
            s->hover_by_ray = true;
        }
    }
    if (s->hover >= 0) return;
    Vec3 tops[PILLAR_COUNT];   /* a local array: view3_pick_nearest only reads it during the call */
    for (int i = 0; i < PILLAR_COUNT; i++) tops[i] = vec3(PILLARS[i].x, PILLARS[i].height, PILLARS[i].z);
    s->hover = view3_pick_nearest(v, tops, PILLAR_COUNT, s->pointer, PICK_RADIUS);
}

void lab_ortho_pick_start(LabOrthoPick *s, Uint64 seed)
{
    (void)seed;   /* the board is a fixed table: no randomness */
    s->yaw = s->prev_yaw = 0.5f;
    s->pitch = s->prev_pitch = 0.75f;
    s->zoom = s->prev_zoom = ZOOM_START;
    s->pointer = vec2((float)GAME_WIDTH * 0.5f, VIEW_MID_Y);
    s->hover = -1;
    s->selected = -1;
}

/* The arrows, the wheel and MOVE: the camera's turn, tilt, zoom and pan. */
static void move_camera(LabOrthoPick *s, const Input *in, float dt)
{
    s->prev_yaw = s->yaw;
    s->prev_pitch = s->pitch;
    s->prev_zoom = s->zoom;
    s->prev_pan_x = s->pan_x;
    s->prev_pan_z = s->pan_z;
    s->yaw += in->axis[AXIS_LOOK_X] * TURN_RATE * dt;
    s->pitch = clampf(s->pitch - in->axis[AXIS_LOOK_Y] * TILT_RATE * dt, TILT_MIN, TILT_MAX);   /* UP (-1) tilts up */
    s->zoom = clampf(s->zoom * SDL_expf(-in->wheel * ZOOM_STEP), ZOOM_MIN, ZOOM_MAX);          /* wheel up: closer */
    /* MOVE slides along the camera's own right and level forward. */
    const float sy = SDL_sinf(s->yaw), cy = SDL_cosf(s->yaw);
    const float right = in->move_x * PAN_RATE * dt, ahead = -in->move_y * PAN_RATE * dt;
    s->pan_x = clampf(s->pan_x + cy * right + sy * ahead, -PAN_LIMIT, PAN_LIMIT);
    s->pan_z = clampf(s->pan_z - sy * right + cy * ahead, -PAN_LIMIT, PAN_LIMIT);
    const float turn = 2.0f * SDL_PI_F;   /* keep the yaw within a turn, moving both so the blend never jumps */
    if (s->yaw > turn)  { s->yaw -= turn; s->prev_yaw -= turn; }
    if (s->yaw < -turn) { s->yaw += turn; s->prev_yaw += turn; }
}

void lab_ortho_pick_update(LabOrthoPick *s, const LabTick *t)
{
    const Input *in = t->in;
    move_camera(s, in, t->dt);
    s->flash = SDL_max(0.0f, s->flash - t->dt / FLASH_TIME);
    if (input_pressed(in, ACTION_ALT)) {
        s->ortho = !s->ortho;
        s->toggles++;
        lab_emit(t, EVT_LAB_BOOM, s->ortho ? 1 : 0, (float)GAME_WIDTH * 0.5f);
    }
    s->pointer_seen = in->mouse_seen;
    if (s->pointer_seen) s->pointer = vec2(in->mouse_x, in->mouse_y);
    View3 v;
    make_view(&v, s->yaw, s->pitch, s->zoom, s->pan_x, s->pan_z, s->ortho);
    pick(s, &v);
    if (input_pressed(in, ACTION_FIRE)) {
        s->selected = s->hover;   /* FIRE on nothing clears the selection */
        if (s->hover >= 0) {
            s->selections++;
            s->flash = 1.0f;
            lab_emit(t, EVT_LAB_PING, s->hover, s->pointer.x);
        }
    }
}

/* ---- Drawing --------------------------------------------------------------- */

/* The grid on the ground, its border brighter. */
static void draw_grid(Renderer *r, const View3 *v)
{
    const float edge = TILE * (float)GRID_HALF;
    for (int i = -GRID_HALF; i <= GRID_HALF; i++) {
        const float at = TILE * (float)i;
        const bool border = i == -GRID_HALF || i == GRID_HALF;
        const Color c = border ? EDGE_COLOR : GRID_COLOR;
        const float w = border ? LINE_WIDTH : LINE_WIDTH * 0.6f;
        view3_line(r, v, vec3(at, 0.0f, -edge), vec3(at, 0.0f, edge), w, c);
        view3_line(r, v, vec3(-edge, 0.0f, at), vec3(edge, 0.0f, at), w, c);
    }
}

/* Does a face with outward 'normal' through 'centre' turn towards the camera? */
static bool faces_camera(const View3 *v, Vec3 normal, Vec3 centre)
{
    if (v->ortho > 0.0f) return vec3_dot(normal, view3_forward(v)) < 0.0f;   /* every ray runs along the view */
    return vec3_dot(normal, vec3_sub(v->eye, centre)) > 0.0f;
}

/* One pillar: its faces that turn to the camera, filled and outlined. */
static void draw_pillar(Renderer *r, const View3 *v, int i, Color line)
{
    const Aabb3 b = pillar_box(i);
    Vec2 c[8];   /* the corners on the screen: bit 1 east, bit 2 top, bit 4 north */
    for (int k = 0; k < 8; k++) {
        const Vec3 p = vec3((k & 1) ? b.max.x : b.min.x, (k & 2) ? b.max.y : b.min.y, (k & 4) ? b.max.z : b.min.z);
        if (!view3_project(v, p, &c[k], NULL)) return;   /* past the near plane: not drawn (the eye stands back) */
    }
    /* Four corners each, going round; the normal; how bright its fill is. */
    static const struct { int k[4]; Vec3 n; float shade; } FACES[5] = {
        { { 1, 3, 7, 5 }, { 1, 0, 0 }, 1.6f },  { { 0, 2, 6, 4 }, { -1, 0, 0 }, 1.2f },
        { { 4, 5, 7, 6 }, { 0, 0, 1 }, 1.4f },  { { 0, 1, 3, 2 }, { 0, 0, -1 }, 1.0f },
        { { 2, 3, 7, 6 }, { 0, 1, 0 }, 2.4f },
    };
    const Vec3 mid = vec3((b.min.x + b.max.x) * 0.5f, (b.min.y + b.max.y) * 0.5f, (b.min.z + b.max.z) * 0.5f);
    const Vec3 half = vec3_scale(vec3_sub(b.max, b.min), 0.5f);
    for (int f = 0; f < 5; f++) {
        const Vec3 n = FACES[f].n;
        const Vec3 centre = vec3_add(mid, vec3(n.x * half.x, n.y * half.y, n.z * half.z));
        if (!faces_camera(v, n, centre)) continue;
        const int *k = FACES[f].k;
        const Color fill = color_scale(FACE_FILL, FACES[f].shade);
        renderer_triangle(r, c[k[0]], c[k[1]], c[k[2]], fill);
        renderer_triangle(r, c[k[0]], c[k[2]], c[k[3]], fill);
        for (int e = 0; e < 4; e++) neon_line(r, c[k[e]], c[k[(e + 1) % 4]], LINE_WIDTH, line);
    }
}

/* The ground marker: a ring where the pointer's ray meets the ground. */
static void draw_ring(Renderer *r, const View3 *v, Vec3 at)
{
    enum { SEGMENTS = 24 };
    for (int k = 0; k < SEGMENTS; k++) {
        const float a0 = 2.0f * SDL_PI_F * (float)k / SEGMENTS, a1 = 2.0f * SDL_PI_F * (float)(k + 1) / SEGMENTS;
        view3_line(r, v, vec3(at.x + RING_RADIUS * SDL_cosf(a0), 0.0f, at.z + RING_RADIUS * SDL_sinf(a0)),
                   vec3(at.x + RING_RADIUS * SDL_cosf(a1), 0.0f, at.z + RING_RADIUS * SDL_sinf(a1)), LINE_WIDTH, RING_COLOR);
    }
    view3_line(r, v, at, vec3(at.x, RING_RADIUS * 1.5f, at.z), LINE_WIDTH * 0.7f, RING_COLOR);
}

/* The pillars far to near: a small insertion sort by the depth of each middle. */
static void draw_pillars(const LabOrthoPick *s, Renderer *r, const View3 *v)
{
    int order[PILLAR_COUNT];
    float depth[PILLAR_COUNT];
    for (int i = 0; i < PILLAR_COUNT; i++) {
        const float d = view3_depth(v, vec3(PILLARS[i].x, PILLARS[i].height * 0.5f, PILLARS[i].z));
        int j = i;
        while (j > 0 && depth[j - 1] < d) {   /* farther first: move the nearer ones along */
            depth[j] = depth[j - 1];
            order[j] = order[j - 1];
            j--;
        }
        depth[j] = d;
        order[j] = i;
    }
    for (int n = 0; n < PILLAR_COUNT; n++) {
        const int i = order[n];
        Color line = PILLAR_COLOR;
        if (i == s->selected) line = color_scale(PICK_COLOR, 1.3f + s->flash);
        if (i == s->hover) line = color_scale(i == s->selected ? PICK_COLOR : HOVER_COLOR, 1.8f);
        draw_pillar(r, v, i, line);
    }
    /* The selected pillar: a ring round its top on the screen, growing out of a fresh selection. */
    Vec2 top;
    if (s->selected >= 0 && view3_project(v, vec3(PILLARS[s->selected].x, PILLARS[s->selected].height, PILLARS[s->selected].z), &top, NULL)) {
        neon_ring(r, top, 34.0f + 30.0f * s->flash, 32, LINE_WIDTH, color_scale(PICK_COLOR, 1.0f + s->flash));
    }
}

void lab_ortho_pick_draw(const LabOrthoPick *s, Renderer *r, float alpha, float time)
{
    (void)time;
    View3 v;
    make_view(&v, lerpf(s->prev_yaw, s->yaw, alpha), lerpf(s->prev_pitch, s->pitch, alpha),
              lerpf(s->prev_zoom, s->zoom, alpha), lerpf(s->prev_pan_x, s->pan_x, alpha),
              lerpf(s->prev_pan_z, s->pan_z, alpha), s->ortho);
    draw_grid(r, &v);
    if (s->on_ground) draw_ring(r, &v, s->ground);
    draw_pillars(s, r, &v);
    /* The pointer itself, a small cross (a snapshot shows no system cursor). */
    const Vec2 p = s->pointer;
    neon_line(r, vec2(p.x - 14.0f, p.y), vec2(p.x + 14.0f, p.y), 2.0f, RING_COLOR);
    neon_line(r, vec2(p.x, p.y - 14.0f), vec2(p.x, p.y + 14.0f), 2.0f, RING_COLOR);

    font_draw_text(r, s->ortho ? "ORTHOGRAPHIC" : "PERSPECTIVE", vec2(60.0f, 130.0f), TEXT_SIZE * 1.3f, FONT_ALIGN_LEFT, MODE_COLOR);
    const char *what = s->hover < 0 ? "UNDER THE POINTER: NOTHING"
                     : s->hover_by_ray ? "UNDER THE POINTER: A PILLAR - THE RAY HITS ITS BOX"
                     : "UNDER THE POINTER: A PILLAR - ITS TOP IS NEAREST";
    font_draw_text(r, what, vec2(60.0f, 175.0f), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT_COLOR);
    font_draw_text(r, "ALT: PERSPECTIVE / ORTHOGRAPHIC    FIRE: SELECT THE LIT PILLAR",
                   vec2((float)GAME_WIDTH * 0.5f, 975.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT_COLOR);
    font_draw_text(r, "ARROWS: TURN AND TILT    WHEEL: ZOOM    MOVE: SLIDE THE BOARD",
                   vec2((float)GAME_WIDTH * 0.5f, 1020.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT_COLOR);
}

void lab_ortho_pick_bot(const LabOrthoPick *s, Input *in, Uint64 tick)
{
    (void)s;   /* the sweep is a pattern in time; the lab picks whatever lies under it */
    const float t = (float)tick;
    in->mouse_x = (float)GAME_WIDTH * 0.5f + 620.0f * SDL_sinf(t * 0.013f);
    in->mouse_y = VIEW_MID_Y + 300.0f * SDL_sinf(t * 0.021f + 0.7f);
    in->mouse_seen = true;
    in->mouse_moved = true;
    in->down[ACTION_FIRE] = (tick % 70) < 2;                     /* a short tap every 70 ticks */
    in->down[ACTION_ALT] = (tick % 240) >= 120 && (tick % 240) < 122;   /* switch the projection every 240 */
    in->axis[AXIS_LOOK_X] = ((tick / 200) % 3 == 0) ? 0.4f : 0.0f;
    in->axis[AXIS_LOOK_Y] = ((tick / 300) % 2 == 0) ? -0.2f : 0.2f;
    in->wheel = (tick % 160 == 40) ? 1.0f : (tick % 160 == 120) ? -1.0f : 0.0f;
}
