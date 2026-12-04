/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 * ============================================================================= */

#include "game/demo_bot.h"

#include "core/config.h"

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->was_down[a] = in->down[a];
    /* On the game-over screen it taps FIRE now and then (to play again);
     * otherwise it holds FIRE. */
    in->down[ACTION_FIRE] = w->phase != PHASE_GAME_OVER || (tick % 30) == 0;
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];

    /* Under the lowest pod; with nothing to chase, sweep from side to side. */
    float target = ((tick / 97) % 2 == 0) ? (float)GAME_WIDTH * 0.85f : (float)GAME_WIDTH * 0.15f;
    float lowest = -1.0e9f;
    for (int i = 0; i < POD_MAX; i++) {
        const Pod *pod = &w->pods[i];   /* borrowed: a look into the World, never changed */
        if (pod->active && pod->pos.y > lowest && pod->pos.y < w->player.pos.y) {
            lowest = pod->pos.y;
            target = pod->pos.x;
        }
    }
    float dx = target - w->player.pos.x;
    in->move_x = dx > 8.0f ? 1.0f : dx < -8.0f ? -1.0f : 0.0f;
    in->move_y = 1.0f;   /* it hugs the bottom edge */
}
