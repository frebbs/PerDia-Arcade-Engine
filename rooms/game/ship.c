/* =============================================================================
 * game/ship.c: the three heroes, how each is earned, and the hero's shape
 * (see ship.h)
 * ============================================================================= */

#include "game/ship.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render/neon.h"

/* Names, texts and colours: design, so they stay in code. Not 'const':
 * SHIPS_row() writes the tuned numbers into the row it hands out. */
static ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = {
        .name = "THE SCOUT", .about = "BALANCED ALL-ROUNDER", .unlock_text = "",
        .art = ART_PLAYER_A, .color = { 0.3f, 0.95f, 1.0f, 1.0f },
    },
    [SHIP_FAST] = {
        .name = "THE RUNNER", .about = "QUICK AND SMALL. SLOWER SHOTS", .unlock_text = "REACH ROOM 5 TO UNLOCK",    /* the room is tune.ship_unlock_wave: keep the two in step */
        .art = ART_PLAYER_B, .color = { 0.55f, 1.0f, 0.45f, 1.0f },
    },
    [SHIP_HEAVY] = {
        .name = "THE GUARD", .about = "SLOW AND BIG. MORE SHOTS", .unlock_text = "REACH ROOM 10 TO UNLOCK",        /* twice tune.ship_unlock_wave */
        .art = ART_PLAYER_C, .color = { 1.0f, 0.65f, 0.25f, 1.0f },
    },
};

/* A row of SHIPS with its numbers filled in from the tuning file, so the
 * code never reads a stale copy (F7 reloads the file while playing). */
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

Vec2 hero_muzzle(Vec2 pos, float size, Vec2 aim)
{
    return vec2_add(pos, vec2_scale(aim, size * 0.95f));
}

void hero_draw(Renderer *r, ShipType type, Vec2 pos, float size, Vec2 aim, float lit)
{
    const float width = tune.vector_line_width, radius = size * 0.5f;
    const Color c = color_scale(ship_def(type)->color, lit);
    const Color gun = color_scale((Color){ 1.0f, 0.9f, 0.5f, 1.0f }, lit * 1.3f);
    /* The body from above: a ring of short lines (neon_poly joins the last point to the first). */
    enum { POINTS = 14 };
    Vec2 ring[POINTS];
    for (int i = 0; i < POINTS; i++) {
        const float a = (float)i / (float)POINTS * 2.0f * SDL_PI_F;
        ring[i] = vec2(SDL_cosf(a) * radius, SDL_sinf(a) * radius);
    }
    neon_poly(r, ring, POINTS, pos, width, c);
    /* Two shoulders across the way he faces ('side' is 'aim' turned a quarter turn), and the gun out in front. */
    const Vec2 side = vec2(-aim.y, aim.x);
    neon_line(r, vec2_add(pos, vec2_scale(side, -radius * 0.6f)), vec2_add(pos, vec2_scale(side, radius * 0.6f)), width, c);
    neon_line(r, vec2_add(pos, vec2_scale(aim, radius * 0.3f)), hero_muzzle(pos, size, aim), width * 1.6f, gun);
    renderer_glow(r, pos, radius * 0.9f, color_with_alpha(c, 0.25f));
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    (void)tilt;   /* "(void)x" tells the compiler "unused on purpose" */
    const ShipDef *def = ship_def(type);
    const float size = height * 0.6f * def->draw_scale;
    const Texture *tex = art_get(art, def->art);
    if (tex != NULL) {   /* a picture, once the game has art */
        const Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
        renderer_sprite(r, tex, pos, size * (float)tex->width / (float)tex->height, size, 0.0f, color_scale(white, lit));
        return;
    }
    hero_draw(r, type, pos, size, vec2(1.0f, 0.0f), lit);
}
