/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>

/* How the bot behaves (not rules: the tuning file is for those). An enemy
 * farther to the right than BOT_ADVANCE_FROM units, and within
 * BOT_ADVANCE_LEVEL units of his height, is walked towards. */
static const float BOT_ADVANCE_FROM = 420.0f, BOT_ADVANCE_LEVEL = 160.0f;

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    /* On the game-over screen it taps FIRE now and then (to play again);
     * otherwise it holds FIRE. */
    in->down[ACTION_FIRE] = w->phase != PHASE_GAME_OVER || (tick % 30) == 0;
    /* JUMP when walking and something is in the way: a pool a step ahead, or
     * a wall that stopped him last tick. (A fresh press each time: it lets
     * go on the ticks in between.) */
    const GroundBody *me_body = &w->player.body;   /* borrowed: a look into the World */
    const bool pool_ahead = ground_kind_at(&w->ground, me_body->pos.x + w->player.aim.x * 60.0f) == GROUND_WATER;
    const bool stuck = in->move_x != 0.0f && me_body->pos.x == me_body->prev_pos.x;
    in->down[ACTION_JUMP] = w->player.alive && me_body->on_ground && (pool_ahead || stuck) && (tick % 2) == 0;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
    in->move_x = in->move_y = 0.0f;

    /* The nearest enemy, if there is one. 'nearest' is a borrowed look into
     * the World: never changed, never freed. */
    const Vec2 me = w->player.body.pos;
    const Enemy *nearest = NULL;
    float best = 1.0e9f;
    for (int i = 0; i < ENEMY_MAX; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        const float d = vec2_length(vec2_sub(e->body.pos, me));
        if (d < best) { best = d; nearest = e; }
    }
    if (nearest == NULL) {   /* nothing to shoot: walk on to the right, to see more of the world */
        in->move_x = 1.0f;
        return;
    }
    /* Which of the eight ways is nearest to the enemy's direction: the angle
     * to it, rounded to a multiple of 45 degrees (a quarter of pi). */
    const Vec2 to = vec2_sub(nearest->body.pos, me);
    const float eighth = SDL_PI_F / 4.0f;
    const float angle = SDL_roundf(SDL_atan2f(to.y, to.x) / eighth) * eighth;
    const Vec2 want = vec2(SDL_cosf(angle), SDL_sinf(angle));
    /* Already pointing that way (the dot product of two unit vectors is 1
     * when they agree): stand and fire. Otherwise push that way for a tick. */
    const Vec2 aim = w->player.aim;
    if (aim.x * want.x + aim.y * want.y > 0.99f) {
        /* ...unless it is still far off to the right, on his level: then he
         * walks towards it, firing (the gun stays pointing that way), so the
         * demo keeps moving through the world. */
        if (to.x > BOT_ADVANCE_FROM && SDL_fabsf(to.y) < BOT_ADVANCE_LEVEL) in->move_x = 1.0f;
        return;
    }
    in->move_x = want.x > 0.3f ? 1.0f : want.x < -0.3f ? -1.0f : 0.0f;
    in->move_y = want.y > 0.3f ? 1.0f : want.y < -0.3f ? -1.0f : 0.0f;
}
