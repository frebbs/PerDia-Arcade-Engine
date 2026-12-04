/* =============================================================================
 * game/world.c: the rules of this game (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game. For now there is one step: the player
 * moves, and the field's edge stops him.
 * The rules never play a sound or draw: they EMIT events (core/events.h);
 * the engine's listeners (sounds, stats, data/achievements.txt) and
 * world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"
#include "game/game_info.h"   /* world_score_run, world_score_best: the score hooks */

#include <SDL3/SDL.h>
#include "core/config.h"   /* GAME_WIDTH, GAME_HEIGHT */
#include "core/tuning.h"   /* tune.*: the numbers in data/tuning.cfg */
#include "systems/run.h"   /* run_speed_percent, run_cheat_switch */

/* Adds an event to this tick's queue, with the snapshot every event carries
 * (wave, lives, score...), so a listener never has to look back into the World. */
static void emit(World *w, EventType type, int value, float x)
{
    GameEvent e = {
        .type = type, .value = value, .x = x,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = true, .perfect = true,
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}

void world_start(World *w, const GameSetup *setup)
{
    /* Copy the setup FIRST: 'setup' may point at w->setup itself ("play
     * again"), which the memset below would wipe. */
    const GameSetup s = *setup;
    SDL_memset(w, 0, sizeof *w);   /* 'sizeof *w': the World's bytes, not the pointer's */
    w->setup         = s;
    w->mode          = s.mode;
    w->difficulty    = s.difficulty;
    w->seed          = s.seed;
    w->demo          = s.demo;
    w->speed_percent = s.speed_percent > 0 ? s.speed_percent : 100;
    w->cheated       = s.infinite_lives || s.cheat_ship;
    w->ship          = (s.ship >= 0 && s.ship < SHIP_COUNT) ? s.ship : (ShipType)0;
    w->wave          = 1;
    w->lives         = difficulty_profile(w->difficulty)->lives;
    w->shake_strength = 1.0f;
    rng_seed(&w->rng, s.seed, 1u);
    w->player.pos = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f);
    w->player.prev_pos = w->player.pos;
    w->phase = PHASE_PLAYING;
    emit(w, EVT_GAME_STARTED, 0, w->player.pos.x);
}

/* The player moves the way the stick or keys push; a diagonal is no faster
 * (a push longer than 1 is scaled back), and the field's edge stops him. */
static void update_player(World *w, const Input *in, float dt)
{
    Player *p = &w->player;
    p->prev_pos = p->pos;
    Vec2 move = vec2(in->move_x, in->move_y);
    const float len = vec2_length(move);
    if (len > 1.0f) move = vec2_scale(move, 1.0f / len);
    p->pos = vec2_add(p->pos, vec2_scale(move, tune.player_speed * dt));
    const float edge = tune.field_margin + tune.player_size * 0.5f;
    p->pos.x = SDL_clamp(p->pos.x, edge, (float)GAME_WIDTH - edge);
    p->pos.y = SDL_clamp(p->pos.y, edge, (float)GAME_HEIGHT - edge);
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->time       += dt;
    w->phase_time += dt;
    if (w->phase == PHASE_PLAYING) update_player(w, in, dt);
}

bool world_hiscore_counts(const World *w)
{
    return !w->cheated && !w->demo && w->speed_percent >= 100;
}

bool world_score_run(const World *w, ScoreEntry *entry)
{
    entry->score = w->score;
    entry->wave  = w->wave;
    entry->ship  = (int)w->ship;
    return world_hiscore_counts(w);
}

void world_score_best(World *w, int best)
{
    w->hi_score = best;   /* shown in the HUD, never raised by the rules */
}

void world_set_speed(World *w, int percent)
{
    w->speed_percent = run_speed_percent(w->speed_percent, percent);   /* once slowed, the run stays marked */
}

float world_music_intensity(const World *w)
{
    (void)w;   /* "(void)x": unused on purpose */
    return 0.5f;
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase == PHASE_GAME_OVER) return;   /* there FIRE means "play again": never pressed for you */
    input_autofire(in, ACTION_FIRE, false);
}

/* ---- Dev cheats ----------------------------------------------------------- */

void world_cheat_set_immortal(World *w, bool on)
{
    run_cheat_switch(&w->cheat_immortal, &w->cheated, on);   /* switching it off doesn't un-cheat the run */
}

int world_cheat_skip_wave(World *w)
{
    w->cheated = true;
    return w->wave;   /* the wave it is at now (app_skip_to_wave) */
}

void world_cheat_clear_wave(World *w)
{
    w->cheated = true;
}
