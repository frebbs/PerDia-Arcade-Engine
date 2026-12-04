/* =============================================================================
 * game/ship.c: the three figures, how each is earned, and how the figure is
 * drawn (see ship.h)
 * ============================================================================= */

#include "game/ship.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render/neon.h"

/* Names, texts and colours: design, so they stay in code. Not 'const':
 * SHIPS_row() writes the tuned numbers into the row it hands out. */
static ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = {
        .name = "THE RUNNER", .about = "BALANCED ALL-ROUNDER", .unlock_text = "",
        .art = ART_PLAYER_A, .color = { 0.3f, 0.95f, 1.0f, 1.0f },
    },
    [SHIP_FAST] = {
        .name = "THE SPRINTER", .about = "QUICK AND SMALL. SLOWER SHOTS", .unlock_text = "REACH WAVE 5 TO UNLOCK",   /* the wave is tune.ship_unlock_wave: keep the two in step */
        .art = ART_PLAYER_B, .color = { 0.55f, 1.0f, 0.45f, 1.0f },
    },
    [SHIP_HEAVY] = {
        .name = "THE HEAVY", .about = "SLOW AND BIG. MORE SHOTS", .unlock_text = "REACH WAVE 10 TO UNLOCK",        /* twice tune.ship_unlock_wave */
        .art = ART_PLAYER_C, .color = { 1.0f, 0.65f, 0.25f, 1.0f },
    },
};

/* A row of SHIPS with its numbers filled in from the tuning file, so the
 * code never reads a stale copy (F7 reloads the file while playing). Every
 * use of the table goes through here. */
static const ShipDef *SHIPS_row(int i)
{
    ShipDef *p = &SHIPS[i];
    p->speed       = tune.ship_speed[i];
    p->shot_speed  = tune.ship_shot_speed[i];
    p->hit_radius  = tune.ship_hit_radius[i];
    p->draw_scale  = tune.ship_draw_scale[i];
    p->extra_shots = tune.ship_extra_shots[i];
    return p;
}

const ShipDef *ship_def(ShipType type)
{
    return SHIPS_row((type >= 0 && type < SHIP_COUNT) ? (int)type : (int)SHIP_BALANCED);
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    if (e->cheated || e->type != EVT_WAVE_STARTED) return false;
    switch (type) {
    case SHIP_FAST:  return e->wave >= tune.ship_unlock_wave;
    case SHIP_HEAVY: return e->wave >= tune.ship_unlock_wave * 2;
    case SHIP_BALANCED:
    case SHIP_COUNT:
    default:         return false;
    }
}

/* ---- The figure --------------------------------------------------------------
 * An armoured trooper, drawn from parts. Every measure is a share of his
 * height 'h', around his middle at (0, 0), +y down the screen:
 *
 *       _n_       helmet with a lit visor, centre at y = -0.36 h
 *      [|#|]=--   pack, chest plate; shoulder at y = -0.18 h: both arms
 *       |_|       reach to the gun, which points along 'aim'
 *       / \       hip at y = +0.12 h; thigh and shin bend at the knee
 *      _/ _\      boots at y = +0.5 h
 *
 * The limbs are TWO-BONE: the hip and the foot (or the shoulder and the
 * hand) are known, and the knee (or elbow) is worked out so that both
 * bones keep their length (limb_joint). That is all "inverse kinematics"
 * is at this size.
 */
static const float HEAD_Y = -0.36f, HEAD_R = 0.13f, SHOULDER_Y = -0.18f, HIP_Y = 0.12f, FOOT_Y = 0.5f;
static const float GRIP = 0.30f;      /* shoulder to the hand on the gun */
static const float BARREL = 0.26f;    /* the hand to the muzzle */
static const float THIGH = 0.21f, SHIN = 0.21f, UPPER_ARM = 0.18f, FOREARM = 0.17f;
static const Color ARMOUR_DARK = { 0.015f, 0.035f, 0.060f, 0.96f };   /* the fill of every plate: hides what is behind him */

Vec2 figure_muzzle(Vec2 pos, float height, Vec2 aim)
{
    Vec2 shoulder = vec2(pos.x, pos.y + SHOULDER_Y * height);
    return vec2_add(shoulder, vec2_scale(aim, (GRIP + BARREL) * height));
}

/* A filled shape with corners 'p' (they must bulge outwards: convex): a
 * fan of triangles from the first corner. */
static void fill_poly(Renderer *r, const Vec2 *p, int count, Color color)
{
    for (int i = 1; i + 1 < count; i++) renderer_triangle(r, p[0], p[i], p[i + 1], color);
}

/* Where the joint between two bones of lengths 'l1' and 'l2' is, when the
 * limb runs from 'a' to 'b'. There are two such places, mirror images
 * across the line a-b: 'towards' picks the one on that side. */
static Vec2 limb_joint(Vec2 a, Vec2 b, float l1, float l2, Vec2 towards)
{
    const Vec2 d = vec2_sub(b, a);
    /* The reach, kept inside what the two bones can do (never 0, never longer than both). */
    const float reach = SDL_clamp(vec2_length(d), 0.001f, (l1 + l2) * 0.999f);
    const Vec2 dir = vec2_scale(d, 1.0f / SDL_max(vec2_length(d), 0.001f));
    /* Along a-b to the point under the joint, then out sideways (Pythagoras). */
    const float along = (l1 * l1 - l2 * l2 + reach * reach) / (2.0f * reach);
    const float out = SDL_sqrtf(SDL_max(l1 * l1 - along * along, 0.0f));
    Vec2 side = vec2(-dir.y, dir.x);
    if (side.x * towards.x + side.y * towards.y < 0.0f) side = vec2(-side.x, -side.y);
    return vec2_add(vec2_add(a, vec2_scale(dir, along)), vec2_scale(side, out));
}

/* One leg: hip to knee to foot, and a boot pointing the way he faces.
 * 'phase' is how far through its step this leg is (the other is half a
 * step behind): the foot swings forward and back, and lifts on the way forward. */
static void draw_leg(Renderer *r, Vec2 pos, float h, float facing, float phase, float width, Color c)
{
    const Vec2 hip = vec2(pos.x, pos.y + HIP_Y * h);
    const float lift = SDL_max(0.0f, SDL_cosf(phase)) * 0.07f * h;
    const Vec2 foot = vec2(pos.x + facing * SDL_sinf(phase) * 0.17f * h, pos.y + FOOT_Y * h - lift);
    const Vec2 knee = limb_joint(hip, foot, THIGH * h, SHIN * h, vec2(facing, 0.0f));   /* knees bend forwards */
    neon_line(r, hip, knee, width * 1.3f, c);
    neon_line(r, knee, foot, width, c);
    neon_line(r, foot, vec2(foot.x + facing * 0.08f * h, foot.y), width * 1.3f, c);
}

/* The pack, the chest plate, the belt and the helmet with its visor. */
static void draw_body(Renderer *r, Vec2 pos, float h, float facing, float width, Color c, float lit)
{
    const float top = pos.y + (SHOULDER_Y - 0.04f) * h, waist = pos.y + (HIP_Y + 0.02f) * h;
    /* The pack on his back: behind the plate, dimmer. */
    const Vec2 pack = vec2(pos.x - facing * 0.15f * h, pos.y - 0.07f * h);
    neon_panel(r, pack, vec2(0.11f * h, 0.22f * h), color_scale(c, 0.6f), ARMOUR_DARK.a);
    /* The chest plate: wide at the shoulders, narrow at the waist. */
    const Vec2 plate[4] = { { pos.x - 0.14f * h, top }, { pos.x + 0.14f * h, top }, { pos.x + 0.09f * h, waist }, { pos.x - 0.09f * h, waist } };
    fill_poly(r, plate, 4, ARMOUR_DARK);
    neon_poly(r, plate, 4, vec2(0.0f, 0.0f), width, c);
    neon_line(r, vec2(pos.x - 0.09f * h, pos.y + (HIP_Y - 0.03f) * h), vec2(pos.x + 0.09f * h, pos.y + (HIP_Y - 0.03f) * h), width * 0.7f, color_scale(c, 0.7f));
    renderer_glow(r, vec2(pos.x + facing * 0.04f * h, pos.y - 0.07f * h), 0.05f * h, color_scale(c, 1.6f));   /* a light on the chest */

    /* The helmet: eight corners, a little taller than wide, with an aerial. */
    enum { HELMET_POINTS = 8 };
    Vec2 helmet[HELMET_POINTS];
    const Vec2 head = vec2(pos.x, pos.y + HEAD_Y * h);
    for (int i = 0; i < HELMET_POINTS; i++) {
        const float a = ((float)i + 0.5f) / (float)HELMET_POINTS * 2.0f * SDL_PI_F;
        helmet[i] = vec2(head.x + SDL_cosf(a) * HEAD_R * h, head.y + SDL_sinf(a) * HEAD_R * 1.08f * h);
    }
    fill_poly(r, helmet, HELMET_POINTS, ARMOUR_DARK);
    neon_poly(r, helmet, HELMET_POINTS, vec2(0.0f, 0.0f), width, c);
    neon_line(r, vec2(head.x - facing * 0.06f * h, head.y - HEAD_R * h), vec2(head.x - facing * 0.10f * h, head.y - (HEAD_R + 0.10f) * h), width * 0.6f, c);
    /* The visor: a bright bar on the side he faces. */
    const Color visor = color_scale((Color){ 0.85f, 1.0f, 1.0f, 1.0f }, lit * 1.7f);
    neon_line(r, vec2(head.x + facing * 0.015f * h, head.y - 0.01f * h), vec2(head.x + facing * 0.105f * h, head.y - 0.01f * h), width * 1.5f, visor);
}

/* Both arms and the gun. The far arm (dimmer) holds the barrel, the near
 * one the grip; the elbows hang down. */
static void draw_arms(Renderer *r, Vec2 pos, float h, Vec2 aim, float width, Color c, float lit)
{
    const Color gun = color_scale((Color){ 1.0f, 0.9f, 0.5f, 1.0f }, lit * 1.3f);
    const Vec2 shoulder = vec2(pos.x, pos.y + SHOULDER_Y * h), down = vec2(0.0f, 1.0f);
    const Vec2 hand = vec2_add(shoulder, vec2_scale(aim, GRIP * h));
    const Vec2 muzzle = figure_muzzle(pos, h, aim);
    const Vec2 fore = vec2_add(hand, vec2_scale(aim, BARREL * 0.45f * h));   /* the far hand, on the barrel */
    const Vec2 far_elbow = limb_joint(shoulder, fore, UPPER_ARM * 1.25f * h, FOREARM * 1.25f * h, down);
    neon_line(r, shoulder, far_elbow, width * 0.8f, color_scale(c, 0.6f));
    neon_line(r, far_elbow, fore, width * 0.8f, color_scale(c, 0.6f));

    /* The gun: a body round the near hand, a stock behind it, the barrel ahead. */
    const Vec2 side = vec2(-aim.y * 0.035f * h, aim.x * 0.035f * h);
    const Vec2 back = vec2_sub(hand, vec2_scale(aim, 0.07f * h)), front = vec2_add(hand, vec2_scale(aim, 0.15f * h));
    const Vec2 body[4] = { vec2_add(back, side), vec2_add(front, side), vec2_sub(front, side), vec2_sub(back, side) };
    fill_poly(r, body, 4, ARMOUR_DARK);
    neon_poly(r, body, 4, vec2(0.0f, 0.0f), width * 0.8f, gun);
    neon_line(r, front, muzzle, width * 1.5f, gun);
    neon_line(r, back, vec2_sub(back, vec2_scale(aim, 0.08f * h)), width * 1.2f, gun);

    const Vec2 elbow = limb_joint(shoulder, hand, UPPER_ARM * h, FOREARM * h, down);
    neon_line(r, shoulder, elbow, width * 1.2f, c);
    neon_line(r, elbow, hand, width, c);
    renderer_glow(r, shoulder, 0.045f * h, color_scale(c, 1.2f));   /* the shoulder plate */
}

void figure_draw(Renderer *r, ShipType type, Vec2 pos, float height, Vec2 aim, float stride, float lit)
{
    const float h = height, width = tune.vector_line_width;
    const Color c = color_scale(ship_def(type)->color, lit);
    /* He faces the way the gun points (straight up or down counts as right). */
    const float facing = aim.x < -0.01f ? -1.0f : 1.0f;
    renderer_glow(r, pos, h * 0.34f, color_with_alpha(c, 0.18f));
    /* Far to near: the far leg (dimmer), the body, the near leg, the arms. */
    draw_leg(r, pos, h, facing, stride + SDL_PI_F, width * 0.8f, color_scale(c, 0.6f));
    draw_body(r, pos, h, facing, width, c, lit);
    draw_leg(r, pos, h, facing, stride, width, c);
    draw_arms(r, pos, h, aim, width, c, lit);
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    (void)tilt;   /* "(void)x" tells the compiler "unused on purpose" */
    const ShipDef *def = ship_def(type);
    const float h = height * def->draw_scale;
    const Texture *tex = art_get(art, def->art);
    if (tex != NULL) {   /* a picture, once the game has art */
        const Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
        renderer_sprite(r, tex, pos, h * (float)tex->width / (float)tex->height, h, 0.0f, color_scale(white, lit));
        return;
    }
    figure_draw(r, type, pos, h, vec2(1.0f, 0.0f), 0.6f, lit);
}
