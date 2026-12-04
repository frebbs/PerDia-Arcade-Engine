/* =============================================================================
 * game/lab_eyeview.c: the EYEVIEW lab (see lab_eyeview.h)
 *
 * The rules (start, update) keep the eye and rebuild the shapes from the
 * table below each tick (poly2_regular, poly2_turned on each EyeShape's poly),
 * then cast a small view (LAB_EYEVIEW_READ_COLUMNS) to read the shape
 * straight ahead with eyeview_profile: the way a game's bot would "see".
 * The drawing casts again at the strip's own resolution from where the eye
 * is between two ticks, and draws the plane, the rays and the strip.
 *
 * The plane is drawn 1:1 in screen units: a shape's corners are where it
 * is on the screen, so no camera is needed (a game with a bigger plane
 * would draw through render/camera.h).
 * ============================================================================= */

#include "game/lab_eyeview.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: screen units, seconds and radians. */
static const float PLANE_X0     = 60.0f;    /* the plane's box on the screen (under the header strip) */
static const float PLANE_Y0     = 112.0f;
static const float PLANE_X1     = 1860.0f;
static const float PLANE_Y1     = 800.0f;
static const float WALK_SPEED   = 300.0f;   /* units a second at a full push */
static const float TURN_RATE    = 2.0f;     /* radians a second at a full push */
static const float SPIN_RATE    = 0.12f;    /* the shapes' turn, radians a second */
static const float VIEW_FOV     = 1.4f;     /* the eye's field of view, radians */
static const float RAY_REACH    = 900.0f;   /* a ray that hits nothing is drawn this long */
static const int   RAY_EVERY    = 8;        /* every how many columns a ray is drawn */
static const float STRIP_Y      = 938.0f;   /* the strip's horizon */
static const float STRIP_HALF   = 48.0f;    /* its glow's half height */
static const float STRIP_CONTRAST = 1.6f;   /* deepens the shading, so a shape's fall-off reads at a glance */
static const float PANEL_Y      = 920.0f;   /* the strip's panel: its middle and height */
static const float PANEL_H      = 180.0f;
static const float TEXT_Y       = 846.0f;   /* the readout's line, inside the strip's panel */
static const float TEXT_SIZE    = 22.0f;
static const float WAYPOINT_NEAR = 40.0f;   /* the bot moves on to the next waypoint this close */
enum { DRAW_COLUMNS = 480 };                /* the strip's columns */

/* The shapes: where, how big, how many corners (0: the oblong, 2: the thin
 * triangle, built from LOCAL_* corners), their own turn and how fast they
 * turn with 'spin' (a factor), and their colour. */
typedef struct ShapeDef {
    float x, y, radius;
    int   sides;
    float angle, turn;
    Color color;
    const char *name;
} ShapeDef;
static const ShapeDef SHAPES[LAB_EYEVIEW_SHAPES] = {
    { 560.0f, 320.0f, 72.0f, 3, 0.0f, 1.0f, { 1.0f, 0.35f, 0.3f, 1.0f }, "TRIANGLE" },
    { 960.0f, 250.0f, 72.0f, 4, 0.785f, -0.7f, { 0.3f, 0.9f, 1.0f, 1.0f }, "SQUARE" },
    { 1360.0f, 320.0f, 72.0f, 5, 0.0f, 0.8f, { 0.45f, 1.0f, 0.45f, 1.0f }, "PENTAGON" },
    { 1360.0f, 620.0f, 72.0f, 6, 0.3f, -0.6f, { 1.0f, 0.85f, 0.3f, 1.0f }, "HEXAGON" },
    { 960.0f, 680.0f, 62.0f, 8, 0.0f, 0.5f, { 0.75f, 0.5f, 1.0f, 1.0f }, "OCTAGON" },
    { 560.0f, 620.0f, 72.0f, 3, 3.14159f, -1.0f, { 1.0f, 0.4f, 0.75f, 1.0f }, "TRIANGLE" },
    { 240.0f, 460.0f, 0.0f, 2, 0.0f, 0.6f, { 1.0f, 0.6f, 0.25f, 1.0f }, "THIN TRIANGLE" },
    { 1690.0f, 460.0f, 0.0f, 0, 1.2f, 0.4f, { 0.55f, 0.75f, 1.0f, 1.0f }, "OBLONG" },
};
static const Vec2 LOCAL_THIN[3] = { { 110.0f, 0.0f }, { -60.0f, -34.0f }, { -60.0f, 34.0f } };
static const Vec2 LOCAL_OBLONG[4] = { { -40.0f, -110.0f }, { 40.0f, -110.0f }, { 40.0f, 110.0f }, { -40.0f, 110.0f } };

/* The fogs FIRE cycles through; the last is clear air (no fog: NULL). */
static const EyeViewFog FOGS[2] = { { 60.0f, 900.0f }, { 30.0f, 480.0f } };
static const char *const FOG_NAMES[3] = { "FOG: LIGHT", "FOG: THICK", "FOG: CLEAR AIR" };
enum { FOG_CHOICES = 3 };

/* The bot's loop: an oval through the middle of the ring of shapes. */
static const Vec2 WAYPOINTS[] = {
    { 960.0f, 380.0f }, { 1180.0f, 420.0f }, { 1200.0f, 500.0f }, { 960.0f, 550.0f }, { 740.0f, 500.0f }, { 720.0f, 420.0f },
};
enum { WAYPOINT_COUNT = sizeof WAYPOINTS / sizeof WAYPOINTS[0] };

static const Color FRAME = { 0.25f, 0.4f, 0.75f, 1.0f };
static const Color EYE   = { 1.0f, 1.0f, 1.0f, 1.0f };
static const Color TEXT  = { 0.55f, 0.7f, 0.85f, 1.0f };

/* The fog for index 'i': a pointer into FOGS, or NULL for clear air. */
static const EyeViewFog *lab_eyeview_fog(int i)
{
    return i < 2 ? &FOGS[i] : NULL;
}

/* The shortest turn from angle a to b, in -pi..pi. */
static float angle_diff(float a, float b)
{
    float d = SDL_fmodf(b - a, 2.0f * SDL_PI_F);
    if (d > SDL_PI_F) d -= 2.0f * SDL_PI_F;
    if (d < -SDL_PI_F) d += 2.0f * SDL_PI_F;
    return d;
}

/* Rebuilds every shape from the table at the shapes' turn 'spin'. */
static void build_shapes(LabEyeview *s)
{
    for (int i = 0; i < LAB_EYEVIEW_SHAPES; i++) {
        const ShapeDef *d = &SHAPES[i];
        const Vec2 at = vec2(d->x, d->y);
        const float angle = d->angle + d->turn * s->spin;
        if (d->sides >= 3) poly2_regular(&s->shapes[i].poly, at, d->radius, d->sides, angle);
        else if (d->sides == 2) poly2_turned(&s->shapes[i].poly, at, angle, LOCAL_THIN, 3);
        else poly2_turned(&s->shapes[i].poly, at, angle, LOCAL_OBLONG, 4);
        s->shapes[i].brightness = 1.0f;
    }
}

/* True if the eye may step from 'from' to 'p': inside the plane, and not
 * into a shape. (A shape that turned onto the eye does not trap it: a step
 * out of a shape it is already in is allowed.) */
static bool free_at(const LabEyeview *s, Vec2 from, Vec2 p)
{
    if (p.x < PLANE_X0 + 10.0f || p.x > PLANE_X1 - 10.0f || p.y < PLANE_Y0 + 10.0f || p.y > PLANE_Y1 - 10.0f) return false;
    for (int i = 0; i < LAB_EYEVIEW_SHAPES; i++) {
        if (poly2_contains(&s->shapes[i].poly, p) && !poly2_contains(&s->shapes[i].poly, from)) return false;
    }
    return true;
}

/* Reads the shape straight ahead: a small cast, the middle column, its profile. */
static void read_ahead(LabEyeview *s)
{
    EyeColumn cols[LAB_EYEVIEW_READ_COLUMNS];
    const EyeViewEye eye = { s->pos, s->facing, VIEW_FOV, LAB_EYEVIEW_READ_COLUMNS };
    const int n = eyeview_cast(&eye, s->shapes, LAB_EYEVIEW_SHAPES, lab_eyeview_fog(s->fog), cols,
                               LAB_EYEVIEW_READ_COLUMNS);
    const int ahead = cols[n / 2].shape;
    EyeProfile p;
    s->ahead = -1;
    if (ahead >= 0 && cols[n / 2].brightness > 0.0f && eyeview_profile(&eye, cols, n, ahead, &p)) {
        s->ahead = ahead;
        s->sharpness = p.sharpness;
        s->drop = p.brightness_drop;
    }
}

void lab_eyeview_start(LabEyeview *s, Uint64 seed)
{
    (void)seed;   /* no randomness: the plane is laid out by hand */
    s->pos = s->prev_pos = WAYPOINTS[0];
    s->facing = s->prev_facing = 0.0f;
    s->waypoint = 1;
    build_shapes(s);
    read_ahead(s);
}

void lab_eyeview_update(LabEyeview *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_pos = s->pos;
    s->prev_facing = s->facing;
    s->spin += SPIN_RATE * t->dt;
    build_shapes(s);

    if (input_pressed(in, ACTION_FIRE)) {
        s->fog = (s->fog + 1) % FOG_CHOICES;
        s->presses++;
        lab_emit(t, EVT_LAB_PING, s->fog, s->pos.x);
    }
    s->facing += in->axis[AXIS_LOOK_X] * TURN_RATE * t->dt;
    if (s->facing > SDL_PI_F) { s->facing -= 2.0f * SDL_PI_F; s->prev_facing -= 2.0f * SDL_PI_F; }
    if (s->facing < -SDL_PI_F) { s->facing += 2.0f * SDL_PI_F; s->prev_facing += 2.0f * SDL_PI_F; }

    /* W (move_y -1) is forward along the facing; D (move_x +1) to the eye's
     * right, a quarter turn clockwise on screen. Each axis of the step is
     * tried on its own, so the eye slides along what it bumps into. */
    const Vec2 fwd = vec2(SDL_cosf(s->facing), SDL_sinf(s->facing));
    const Vec2 right = vec2(-fwd.y, fwd.x);
    const Vec2 step = vec2_scale(vec2_add(vec2_scale(fwd, -in->move_y), vec2_scale(right, in->move_x)), WALK_SPEED * t->dt);
    if (free_at(s, s->pos, vec2(s->pos.x + step.x, s->pos.y))) s->pos.x += step.x;
    if (free_at(s, s->pos, vec2(s->pos.x, s->pos.y + step.y))) s->pos.y += step.y;

    if (vec2_length(vec2_sub(WAYPOINTS[s->waypoint], s->pos)) < WAYPOINT_NEAR) {
        s->waypoint = (s->waypoint + 1) % WAYPOINT_COUNT;
        if (s->waypoint == 1) s->laps++;
    }
    read_ahead(s);
}

/* The eye between two ticks. */
static EyeViewEye eye_at(const LabEyeview *s, float alpha, int columns)
{
    const EyeViewEye eye = { vec2_lerp(s->prev_pos, s->pos, alpha),
                             s->prev_facing + angle_diff(s->prev_facing, s->facing) * alpha, VIEW_FOV, columns };
    return eye;
}

/* The plane from above: its frame, the rays (faint, as bright as the fog
 * lets through), the shapes and the eye. */
static void draw_plane(const LabEyeview *s, Renderer *r, const EyeViewEye *eye, const EyeColumn *cols, int n)
{
    const Vec2 box[4] = { { PLANE_X0, PLANE_Y0 }, { PLANE_X1, PLANE_Y0 }, { PLANE_X1, PLANE_Y1 }, { PLANE_X0, PLANE_Y1 } };
    neon_poly(r, box, 4, vec2(0.0f, 0.0f), 1.5f, color_scale(FRAME, 0.6f));
    const EyeViewFog *fog = lab_eyeview_fog(s->fog);
    for (int i = 0; i < n; i += RAY_EVERY) {
        const float a = eyeview_column_angle(eye, i);
        const float reach = cols[i].shape >= 0 ? cols[i].distance : (fog != NULL ? fog->sight : RAY_REACH);
        const Color c = cols[i].shape >= 0 ? SHAPES[cols[i].shape].color : EYE;
        const float light = eyeview_fog(fog, reach);
        const Vec2 end = vec2_add(eye->pos, vec2_scale(vec2(SDL_cosf(a), SDL_sinf(a)), SDL_min(reach, RAY_REACH)));
        renderer_line(r, eye->pos, end, 1.0f, color_with_alpha(c, 0.08f + 0.22f * light));
    }
    for (int i = 0; i < LAB_EYEVIEW_SHAPES; i++) {
        const float k = i == s->ahead ? 1.0f : 0.6f;   /* the shape ahead stands out */
        neon_poly(r, s->shapes[i].poly.points, s->shapes[i].poly.count, vec2(0.0f, 0.0f), 3.0f, color_scale(SHAPES[i].color, k));
    }
    /* The eye: a small arrowhead pointing where it looks. */
    const Vec2 f = vec2(SDL_cosf(eye->facing), SDL_sinf(eye->facing));
    const Vec2 side = vec2(-f.y, f.x);
    const Vec2 head[3] = { vec2_add(eye->pos, vec2_scale(f, 16.0f)),
                           vec2_add(eye->pos, vec2_add(vec2_scale(f, -10.0f), vec2_scale(side, 10.0f))),
                           vec2_add(eye->pos, vec2_add(vec2_scale(f, -10.0f), vec2_scale(side, -10.0f))) };
    neon_poly(r, head, 3, vec2(0.0f, 0.0f), 2.5f, EYE);
}

/* The readout: the controls on the left and the shape ahead on the right
 * of the strip's panel; the fog in the plane's top-left corner. */
static void draw_readout(const LabEyeview *s, Renderer *r)
{
    font_draw_text(r, FOG_NAMES[s->fog], vec2(PLANE_X0 + 20.0f, PLANE_Y0 + 16.0f), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT);
    font_draw_text(r, "WASD: WALK  ARROWS: TURN  FIRE: FOG", vec2(90.0f, TEXT_Y), TEXT_SIZE, FONT_ALIGN_LEFT, TEXT);
    char text[80];   /* snprintf never writes past 'sizeof text' bytes */
    if (s->ahead >= 0) {
        snprintf(text, sizeof text, "AHEAD: %s  SHARPNESS %.2f  DROP %.2f", SHAPES[s->ahead].name, (double)s->sharpness,
                 (double)s->drop);
    } else {
        snprintf(text, sizeof text, "AHEAD: NOTHING SEEN");
    }
    font_draw_text(r, text, vec2(1830.0f, TEXT_Y), TEXT_SIZE, FONT_ALIGN_RIGHT, TEXT);
}

void lab_eyeview_draw(const LabEyeview *s, Renderer *r, float alpha, float time)
{
    (void)time;
    /* 'static': 480 columns (about 6 KB) kept off the stack; filled and used
     * within this call only (drawing keeps nothing between frames). */
    static EyeColumn cols[DRAW_COLUMNS];
    const EyeViewEye eye = eye_at(s, alpha, DRAW_COLUMNS);
    const int n = eyeview_cast(&eye, s->shapes, LAB_EYEVIEW_SHAPES, lab_eyeview_fog(s->fog), cols, DRAW_COLUMNS);
    draw_plane(s, r, &eye, cols, n);

    neon_panel(r, vec2((float)GAME_WIDTH * 0.5f, PANEL_Y), vec2(1800.0f, PANEL_H), FRAME, 0.92f);
    Color colors[LAB_EYEVIEW_SHAPES];
    for (int i = 0; i < LAB_EYEVIEW_SHAPES; i++) colors[i] = SHAPES[i].color;
    EyeViewStrip strip = eyeview_strip_default(90.0f, 1830.0f, STRIP_Y, STRIP_HALF);
    strip.contrast = STRIP_CONTRAST;
    eyeview_draw_strip(r, &strip, &eye, cols, n, colors, LAB_EYEVIEW_SHAPES);
    draw_readout(s, r);
}

void lab_eyeview_bot(const LabEyeview *s, Input *in, Uint64 tick)
{
    const Vec2 to = vec2_sub(WAYPOINTS[s->waypoint], s->pos);
    const float turn = angle_diff(s->facing, SDL_atan2f(to.y, to.x));
    in->axis[AXIS_LOOK_X] = clampf(turn * 3.0f, -1.0f, 1.0f);
    in->axis[AXIS_MOVE_Y] = SDL_fabsf(turn) < 0.5f ? -0.8f : -0.2f;   /* forward, slower while turning */
    in->down[ACTION_FIRE] = (tick % 400) == 200;                        /* a new fog now and then */
}
