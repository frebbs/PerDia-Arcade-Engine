/* =============================================================================
 * game/ship.c: the craft table, how each is earned, and how each is drawn
 * (see ship.h)
 * ============================================================================= */

#include "game/ship.h"

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render/neon.h"

/* Names, texts, sprites and colours: design, so they stay in code. Not
 * 'const': SHIPS_row() writes the tuned numbers into the row it hands out. */
static ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = {
        .name = "THE ARROW", .about = "BALANCED ALL-ROUNDER", .unlock_text = "",
        .art = ART_SHIP_A, .color = { 0.3f, 0.95f, 1.0f, 1.0f },
    },
    [SHIP_FAST] = {
        .name = "THE DART", .about = "QUICK AND SMALL. SLOWER SHOT", .unlock_text = "REACH WAVE 5 TO UNLOCK",   /* the wave is tune.ship_unlock_wave: keep the two in step */
        .art = ART_SHIP_B, .color = { 0.55f, 1.0f, 0.45f, 1.0f },
    },
    [SHIP_HEAVY] = {
        .name = "THE WEDGE", .about = "SLOW AND BROAD. TWO SHOTS", .unlock_text = "REACH THE TOP COMBO TO UNLOCK",
        .art = ART_SHIP_C, .color = { 1.0f, 0.65f, 0.25f, 1.0f },
    },
};

/* A row of SHIPS with its numbers filled in from the tuning file, so the
 * code never reads a stale copy (F7 reloads the file while playing). Every
 * use of the table goes through here. */
static const ShipDef *SHIPS_row(int i)
{
    ShipDef *p = &SHIPS[i];
    p->speed         = tune.ship_speed[i];
    p->shot_speed    = tune.ship_shot_speed[i];
    p->hit_radius    = tune.ship_hit_radius[i];
    p->draw_scale    = tune.ship_draw_scale[i];
    p->extra_shots   = tune.ship_extra_shots[i];
    return p;
}

const ShipDef *ship_def(ShipType type)
{
    return SHIPS_row((type >= 0 && type < SHIP_COUNT) ? (int)type : (int)SHIP_BALANCED);
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    if (e->cheated) return false;
    switch (type) {
    case SHIP_FAST:  return e->type == EVT_WAVE_STARTED && e->wave >= tune.ship_unlock_wave;
    case SHIP_HEAVY: return e->type == EVT_COMBO_CHANGED && e->value >= tune.combo_max;
    case SHIP_BALANCED:
    case SHIP_COUNT:
    default:         return false;
    }
}

/* The vector hulls: each craft's outline as points around (0, 0), in units
 * of HALF its height ('a'), nose up. Three shapes that read apart at a
 * glance: an arrow, a thin swept dart, a blunt wide wedge. */
static void draw_hull(Renderer *r, ShipType type, Vec2 pos, float a, float tilt, Color c)
{
    static const Vec2 BALANCED[7] = { { 0, -1 }, { 0.22f, -0.1f }, { 0.8f, 0.35f }, { 0.25f, 0.3f }, { 0, 1 }, { -0.25f, 0.3f }, { -0.8f, 0.35f } };
    static const Vec2 FAST[7]     = { { 0, -1 }, { 0.14f, 0.0f }, { 0.62f, 0.75f }, { 0.12f, 0.45f }, { 0, 0.8f }, { -0.12f, 0.45f }, { -0.62f, 0.75f } };
    static const Vec2 HEAVY[7]    = { { -0.3f, -0.8f }, { 0.3f, -0.8f }, { 0.95f, 0.5f }, { 0.4f, 0.75f }, { 0, 0.45f }, { -0.4f, 0.75f }, { -0.95f, 0.5f } };
    /* 'shape' points at one of the three arrays above (an array's name
     * turns into a pointer to its first element). */
    const Vec2 *shape = type == SHIP_FAST ? FAST : type == SHIP_HEAVY ? HEAVY : BALANCED;
    Vec2 pts[7];
    for (int i = 0; i < 7; i++) pts[i] = vec2((shape[i].x + tilt * 0.12f * shape[i].y) * a, shape[i].y * a);   /* a small lean */
    neon_poly(r, pts, 7, pos, tune.vector_line_width, c);
    renderer_glow(r, pos, a * 0.3f, c);
    if (type == SHIP_HEAVY) {   /* its two barrels */
        renderer_line(r, vec2(pos.x - a * 0.3f, pos.y - a * 0.8f), vec2(pos.x - a * 0.3f, pos.y - a * 1.05f), tune.vector_line_width, c);
        renderer_line(r, vec2(pos.x + a * 0.3f, pos.y - a * 0.8f), vec2(pos.x + a * 0.3f, pos.y - a * 1.05f), tune.vector_line_width, c);
    }
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    const ShipDef *def = ship_def(type);
    const float h = height * def->draw_scale;
    const Texture *tex = art_get(art, def->art);
    if (tex != NULL) {
        const Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
        renderer_sprite(r, tex, pos, h * (float)tex->width / (float)tex->height, h, tilt * tune.player_tilt_angle, color_scale(white, lit));
        return;
    }
    draw_hull(r, type, pos, h * 0.5f, tilt, color_scale(def->color, lit));
}
