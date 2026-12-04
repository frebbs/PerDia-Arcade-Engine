/* =============================================================================
 * game/lab_rig3d.c: the RIG 3D lab (see lab_rig3d.h)
 *
 * The craft's place and turn are a function of the lab's clock (craft_at),
 * so update and draw agree on it and a frame between two ticks asks for
 * the time in between. Update hands the rig the craft as its SUBJECT and
 * the controls as radians; draw reads the rig's eye and basis at 'alpha'
 * and builds a rolling camera from them (make_view), the same one update
 * builds to pick with.
 *
 * Everything is drawn as lines clipped at the near plane (view3r_line), so
 * nothing needs sorting and the first-person view, whose eye sits inside
 * the craft, simply loses the lines behind it.
 * ============================================================================= */

#include "game/lab_rig3d.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "render/font.h"
#include "render/neon.h"
#include "render/uiview.h"
#include "render3d/clip3d.h"
#include "render3d/dvec3.h"
#include "render3d/orient3d.h"
#include "render3d/uiview3d.h"

/* The lab's numbers: world units (metres), screen units, seconds, radians. */
static const float VIEW_FOV     = 1.1f;     /* the field across the screen's width */
static const float VIEW_NEAR    = 0.15f;
static const float BLEND_TIME   = 0.8f;     /* seconds a change of rig takes */
static const float SWING_RATE   = 1.6f;     /* MOVE and LOOK at a full push, radians a second */
static const float LAP_RATE     = 0.35f;    /* the craft's figure: radians of it a second */
static const float FIGURE_X     = 13.0f;    /* the figure's half width (east) */
static const float FIGURE_Z     = 8.0f;     /* and half depth (north) */
static const float FLY_HEIGHT   = 4.0f;
static const double CRAFT_RADIUS = 1.5;     /* the ball the craft fits in: what the rig is sized for (rig3_fit) */
static const float BANK         = 0.5f;     /* how far it banks at the figure's tightest, radians */
static const float PICK_RADIUS  = 70.0f;    /* screen units: the nearest pillar top within this is lit */
static const float TILE         = 4.0f;     /* the grid's squares */
static const int   GRID_HALF    = 5;        /* squares from the middle to an edge */
static const float PILLAR_HALF  = 0.7f;     /* half a pillar's width */
static const float LINE_WIDTH   = 2.5f;
static const float TEXT_SIZE    = 24.0f;

/* The pillars: where each stands and how high it is. */
typedef struct Pillar {
    float x, z, height;
} Pillar;
static const Pillar PILLARS[] = {
    { -16.0f, -14.0f, 5.0f }, { 16.0f, 14.0f, 7.0f }, { -16.0f, 14.0f, 3.0f }, { 16.0f, -14.0f, 4.0f },
    { 0.0f, 16.0f, 6.0f },    { 0.0f, -16.0f, 2.5f }, { -6.5f, 0.0f, 2.0f },   { 6.5f, 0.0f, 2.0f },
};
enum { PILLAR_COUNT = sizeof PILLARS / sizeof PILLARS[0] };   /* bytes of the table / bytes of one entry */

/* The rigs' names, in Rig3Kind's order. */
static const char *const RIG_NAMES[RIG3_KINDS] = { "FIRST PERSON", "THIRD PERSON", "ORBIT", "TOP" };

/* Colours: art direction, so they stay in code. */
static const Color GRID_COLOR   = { 0.15f, 0.35f, 0.55f, 1.0f };
static const Color EDGE_COLOR   = { 0.3f, 0.7f, 1.0f, 1.0f };
static const Color PILLAR_COLOR = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HOVER_COLOR  = { 1.0f, 1.0f, 1.0f, 1.0f };
static const Color CRAFT_COLOR  = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color MARK_COLOR   = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color TEXT_COLOR   = { 0.55f, 0.7f, 0.85f, 1.0f };

/* The craft at 'clock' seconds: a figure of eight, facing the way it
 * goes, banked into its turns. The rig's subject (a flat world: the level
 * frame is the identity). */
static Rig3Subject craft_at(float clock)
{
    const float a = clock * LAP_RATE;
    const Vec3 pos = vec3(FIGURE_X * SDL_sinf(a), FLY_HEIGHT + 0.6f * SDL_sinf(a * 3.0f), FIGURE_Z * SDL_sinf(a * 2.0f));
    /* The way it goes: the figure's derivative. */
    const float yaw = SDL_atan2f(FIGURE_X * SDL_cosf(a), 2.0f * FIGURE_Z * SDL_cosf(a * 2.0f));
    const Basis3 basis = basis3_from_yaw_pitch_roll(yaw, 0.0f, BANK * SDL_sinf(a * 2.0f) * SDL_cosf(a));
    return rig3_subject(dvec3_from_vec3(pos), &basis);
}

/* The camera of a rig's pose; 'v' is the caller's. */
static void make_view(View3R *v, DVec3 eye, const Basis3 *basis)
{
    view3r_init(v, dvec3_to_vec3(eye), basis, VIEW_FOV, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
                vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), VIEW_NEAR);
}

static Vec3 pillar_top(int i)
{
    return vec3(PILLARS[i].x, PILLARS[i].height, PILLARS[i].z);
}

void lab_rig3d_start(LabRig3d *s, Uint64 seed)
{
    (void)seed;   /* the flight is a fixed figure: no randomness */
    rig3_init(&s->rig, RIG3_THIRD);
    rig3_fit(&s->rig, CRAFT_RADIUS);   /* the distances and their limits, sized for the craft */
    s->rig.p.first_offset = vec3(0.0f, 0.45f, 0.1f);   /* the pilot's eyes: a little up and forward */
    s->rig.p.third_pivot_up = 0.8f;
    rig3_set_look(&s->rig, RIG3_THIRD, 0.0f, 0.3f, 9.0);
    rig3_set_look(&s->rig, RIG3_ORBIT, 0.6f, 0.5f, 24.0);
    rig3_set_look(&s->rig, RIG3_TOP, 0.0f, 0.0f, 42.0);
    const Rig3Subject craft = craft_at(0.0f);
    rig3_place(&s->rig, &craft);
    s->pointer = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f);
    s->hover = -1;
}

void lab_rig3d_update(LabRig3d *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_clock = s->clock;
    s->clock += t->dt;
    if (input_pressed(in, ACTION_FIRE)) {
        rig3_set_kind(&s->rig, (Rig3Kind)((s->rig.kind + 1) % RIG3_KINDS), BLEND_TIME);
        s->switches++;
        lab_emit(t, EVT_LAB_PING, (int)s->rig.kind, (float)GAME_WIDTH * 0.5f);
    }
    if (input_pressed(in, ACTION_ALT)) s->rig.p.top_heading_up = !s->rig.p.top_heading_up;
    /* The controls as the rig takes them: radians this tick, wheel notches.
     * UP (-1) looks up, which is a pitch the other way (positive is down). */
    const Rig3Input look = {
        .yaw = clampf(in->move_x + in->axis[AXIS_LOOK_X], -1.0f, 1.0f) * SWING_RATE * t->dt,
        .pitch = clampf(in->move_y + in->axis[AXIS_LOOK_Y], -1.0f, 1.0f) * SWING_RATE * t->dt,
        .zoom = in->wheel,
    };
    const Rig3Subject craft = craft_at(s->clock);
    rig3_update(&s->rig, &craft, &look, t->dt);

    /* The pillar under the pointer, through the seam: the same question
     * whichever renderer had drawn the world. */
    s->pointer_seen = in->mouse_seen ? 1 : 0;
    if (in->mouse_seen) s->pointer = vec2(in->mouse_x, in->mouse_y);
    View3R v;
    const Basis3 basis = rig3_basis_at(&s->rig, 1.0f);
    make_view(&v, rig3_eye_at(&s->rig, 1.0f), &basis);
    const UiView ui = ui_view_from_view3r(&v);
    Vec3 tops[PILLAR_COUNT];   /* a local array: the pick only reads it during the call */
    for (int i = 0; i < PILLAR_COUNT; i++) tops[i] = pillar_top(i);
    s->hover = ui_view_pick_nearest3(&ui, tops, PILLAR_COUNT, s->pointer, PICK_RADIUS);
    if (s->hover >= 0) s->hovers++;
}

/* ---- Drawing --------------------------------------------------------------- */

/* The grid on the ground, its border brighter. */
static void draw_grid(Renderer *r, const View3R *v)
{
    const float edge = TILE * (float)GRID_HALF;
    for (int i = -GRID_HALF; i <= GRID_HALF; i++) {
        const float at = TILE * (float)i;
        const bool border = i == -GRID_HALF || i == GRID_HALF;
        const Color c = border ? EDGE_COLOR : GRID_COLOR;
        const float w = border ? LINE_WIDTH : LINE_WIDTH * 0.6f;
        view3r_line(r, v, vec3(at, 0.0f, -edge), vec3(at, 0.0f, edge), w, c);
        view3r_line(r, v, vec3(-edge, 0.0f, at), vec3(edge, 0.0f, at), w, c);
    }
}

/* One pillar: the twelve edges of its box. */
static void draw_pillar(Renderer *r, const View3R *v, int i, Color color)
{
    const Pillar *p = &PILLARS[i];
    Vec3 c[8];   /* the corners: bit 1 east, bit 2 top, bit 4 north */
    for (int k = 0; k < 8; k++) {
        c[k] = vec3(p->x + ((k & 1) ? PILLAR_HALF : -PILLAR_HALF), (k & 2) ? p->height : 0.0f,
                    p->z + ((k & 4) ? PILLAR_HALF : -PILLAR_HALF));
    }
    for (int k = 0; k < 8; k++) {
        /* Each edge joins two corners that differ in one bit; drawn once, from the corner without it. */
        for (int bit = 1; bit <= 4; bit <<= 1) {
            if ((k & bit) == 0) view3r_line(r, v, c[k], c[k | bit], LINE_WIDTH, color);
        }
    }
}

/* The craft: a dart of a few lines, in its own axes (x right, y up, z forward). */
static void draw_craft(Renderer *r, const View3R *v, const Rig3Subject *craft)
{
    static const Vec3 SHAPE[][2] = {
        { { 0.0f, 0.0f, 1.6f }, { -1.1f, 0.0f, -1.0f } }, { { 0.0f, 0.0f, 1.6f }, { 1.1f, 0.0f, -1.0f } },
        { { -1.1f, 0.0f, -1.0f }, { 0.0f, 0.0f, -0.5f } }, { { 1.1f, 0.0f, -1.0f }, { 0.0f, 0.0f, -0.5f } },
        { { 0.0f, 0.0f, 1.6f }, { 0.0f, 0.0f, -0.5f } },   { { 0.0f, 0.0f, -0.5f }, { 0.0f, 0.7f, -1.0f } },
        { { 0.0f, 0.7f, -1.0f }, { 0.0f, 0.0f, 0.3f } },
    };
    const Vec3 at = dvec3_to_vec3(craft->pos);
    for (size_t i = 0; i < SDL_arraysize(SHAPE); i++) {
        view3r_line(r, v, vec3_add(at, basis3_to_world(&craft->basis, SHAPE[i][0])),
                    vec3_add(at, basis3_to_world(&craft->basis, SHAPE[i][1])), LINE_WIDTH, color_scale(CRAFT_COLOR, 1.5f));
    }
}

/* The interface's part: a ring on the screen where each pillar's top is
 * projected, the lit one larger and named. */
static void draw_marks(const LabRig3d *s, Renderer *r, const View3R *v)
{
    const UiView ui = ui_view_from_view3r(v);
    for (int i = 0; i < PILLAR_COUNT; i++) {
        Vec2 at;
        if (!ui_view_project(&ui, dvec3_from_vec3(pillar_top(i)), &at, NULL)) continue;   /* behind the camera */
        if (i != s->hover) {
            neon_ring(r, at, 16.0f, 16, 2.0f, MARK_COLOR);
            continue;
        }
        char name[24];
        snprintf(name, sizeof name, "PILLAR %d", i + 1);
        neon_ring(r, at, 30.0f, 24, 3.0f, color_scale(MARK_COLOR, 1.6f));
        font_draw_text(r, name, vec2(at.x, at.y - 70.0f), TEXT_SIZE, FONT_ALIGN_CENTER, MARK_COLOR);
    }
}

void lab_rig3d_draw(const LabRig3d *s, Renderer *r, float alpha, float time)
{
    (void)time;
    View3R v;
    const Basis3 basis = rig3_basis_at(&s->rig, alpha);
    make_view(&v, rig3_eye_at(&s->rig, alpha), &basis);
    const Rig3Subject craft = craft_at(lerpf(s->prev_clock, s->clock, alpha));
    draw_grid(r, &v);
    for (int i = 0; i < PILLAR_COUNT; i++) draw_pillar(r, &v, i, i == s->hover ? color_scale(HOVER_COLOR, 1.8f) : PILLAR_COLOR);
    draw_craft(r, &v, &craft);
    draw_marks(s, r, &v);
    /* The pointer itself, a small cross (a snapshot shows no system cursor). */
    const Vec2 p = s->pointer;
    neon_line(r, vec2(p.x - 14.0f, p.y), vec2(p.x + 14.0f, p.y), 2.0f, MARK_COLOR);
    neon_line(r, vec2(p.x, p.y - 14.0f), vec2(p.x, p.y + 14.0f), 2.0f, MARK_COLOR);

    char line[64];
    snprintf(line, sizeof line, "RIG: %s%s", RIG_NAMES[s->rig.kind], s->rig.blending ? " ..." : "");
    font_draw_text(r, line, vec2(60.0f, 130.0f), TEXT_SIZE * 1.3f, FONT_ALIGN_LEFT, MARK_COLOR);
    if (s->rig.kind == RIG3_TOP) {
        font_draw_text(r, s->rig.p.top_heading_up ? "HEADING UP" : "NORTH UP", vec2(60.0f, 175.0f), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT_COLOR);
    }
    font_draw_text(r, "FIRE: NEXT RIG    MOVE / ARROWS: SWING    WHEEL: DISTANCE    ALT: MAP UP",
                   vec2((float)GAME_WIDTH * 0.5f, 975.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT_COLOR);
    font_draw_text(r, "RINGS: THE PILLARS' TOPS PROJECTED    THE POINTER LIGHTS THE NEAREST",
                   vec2((float)GAME_WIDTH * 0.5f, 1020.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT_COLOR);
}

void lab_rig3d_bot(const LabRig3d *s, Input *in, Uint64 tick)
{
    (void)s;   /* a pattern in time: the lab shows whatever rig and pillar it lands on */
    const float t = (float)tick;
    in->down[ACTION_FIRE] = (tick % 150) >= 100 && (tick % 150) < 102;   /* the next rig every 150 ticks */
    in->down[ACTION_ALT] = (tick % 400) >= 380 && (tick % 400) < 382;
    in->axis[AXIS_LOOK_X] = 0.5f * SDL_sinf(t * 0.02f);
    in->axis[AXIS_LOOK_Y] = 0.3f * SDL_sinf(t * 0.031f + 1.0f);
    in->wheel = (tick % 90 == 30) ? 1.0f : (tick % 90 == 75) ? -1.0f : 0.0f;
    in->mouse_x = (float)GAME_WIDTH * 0.5f + 700.0f * SDL_sinf(t * 0.011f);
    in->mouse_y = (float)GAME_HEIGHT * 0.5f + 320.0f * SDL_sinf(t * 0.017f + 0.7f);
    in->mouse_seen = true;
    in->mouse_moved = true;
}
