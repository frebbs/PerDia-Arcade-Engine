/* =============================================================================
 * game/ship.c: the one craft the launch screen shows (see ship.h)
 *
 * The player's shape itself is drawn by player_draw (game/world_draw.c).
 * ============================================================================= */

#include "game/ship.h"

#include "core/tuning.h"
#include "game/world.h"   /* player_draw */

/* A macro, not a 'static const Color': a static table's initializer must be a
 * constant expression, and C does not count a const variable as one (GCC
 * accepts it as an extension, Clang does not). */
#define BODY_RGBA { 0.3f, 0.95f, 1.0f, 1.0f }

/* 'static const': one table, built into the program, never changed. */
static const ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = {
        .name = "THE PLAYER", .about = "ONE SHAPE THAT MOVES", .unlock_text = "",
        .color = BODY_RGBA, .speed = 1.0f, .shot_speed = 1.0f, .extra_shots = 0,
    },
};

const ShipDef *ship_def(ShipType type)
{
    return &SHIPS[(type >= 0 && type < SHIP_COUNT) ? (int)type : (int)SHIP_BALANCED];
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    (void)type; (void)e;   /* "(void)x": unused on purpose */
    return false;          /* the one craft is always open: nothing to earn */
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    (void)art; (void)type; (void)tilt;   /* no pictures, one craft, no tilt */
    player_draw(r, pos, height / tune.player_size * 0.5f, lit);
}
