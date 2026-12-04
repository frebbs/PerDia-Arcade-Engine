/* =============================================================================
 * game/demo_bot.c: the scripted player (see demo_bot.h)
 *
 * It walks a slow figure of eight round the middle of the field: the tick
 * says where it is going, so the bot keeps no state. A game's own bot plays
 * its own rules (the example games' game/demo_bot.c).
 * ============================================================================= */

#include "game/demo_bot.h"

#include <SDL3/SDL.h>
#include "core/config.h"   /* GAME_WIDTH, GAME_HEIGHT, GAME_TICK_RATE */

void demo_bot_input(const World *w, Input *in, Uint64 tick)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        in->was_down[a] = in->down[a];
        in->down[a] = false;
        in->pressed[a] = false;
    }
    /* The point to walk to: a figure of eight, once round in 12 seconds. */
    const float t = (float)(tick % (12u * GAME_TICK_RATE)) / (float)GAME_TICK_RATE * (2.0f * SDL_PI_F / 12.0f);
    const Vec2 goal = vec2((float)GAME_WIDTH * (0.5f + 0.3f * SDL_sinf(t)), (float)GAME_HEIGHT * (0.5f + 0.25f * SDL_sinf(2.0f * t)));
    const Vec2 to = vec2_sub(goal, w->player.pos);
    const float far = vec2_length(to);
    const Vec2 move = far > 8.0f ? vec2_scale(to, 1.0f / far) : vec2(0.0f, 0.0f);
    in->move_x = move.x;
    in->move_y = move.y;
}
