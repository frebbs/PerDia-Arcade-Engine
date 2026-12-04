/* =============================================================================
 * game/world.c: the rules of the sample game (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game:
 *   the ship moves and fires -> shots fly and hit pods -> the wave's pods
 *   arrive and drift -> a pod touching the ship costs a life -> the wave is
 *   cleared when no pod is left.
 * The rules never play a sound or draw: they EMIT events (core/events.h) and
 * spawn particles; the engine's listeners and world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"
#include "game/game_info.h"   /* world_score_run, world_score_best: the score hooks */

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

/* Effect colours (art direction: colours stay in code). */
static const Color POD_SPARK  = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color SHOT_SPARK = { 0.3f, 0.9f, 1.0f, 1.0f };

/* Adds an event to this tick's queue, with the snapshot every event carries
 * (wave, lives, score...), so a listener never has to look back into the World. */
static void emit(World *w, EventType type, int value, float x)
{
    GameEvent e = {
        .type = type, .value = value, .x = x,
        .wave = w->wave, .lives = w->lives, .score = w->score,
        .difficulty = (int)w->difficulty, .mode = (int)w->mode,
        .flawless = !w->wave_life_lost, .perfect = w->wave_misses == 0,
        .cheated = w->cheated || w->demo,
    };
    events_push(&w->events, &e);
}

static void set_phase(World *w, WorldPhase phase)
{
    w->phase = phase;
    w->phase_time = 0.0f;
}

/* The combo (systems/run.h): each pod shot within tune.combo_window of the
 * last raises the multiplier by one (up to tune.combo_max); waiting too
 * long, or losing a life, drops it back to 1. The engine keeps the count;
 * the game says what happened. */
static void combo_break(World *w)
{
    if (run_combo_break(&w->combo)) emit(w, EVT_COMBO_CHANGED, 1, w->player.pos.x);
}

/* Points, times the difficulty's multiplier; may earn an extra life
 * (systems/run.h: one event for each life won, after the score's). */
static void add_score(World *w, int points, float x)
{
    const int gained = run_points(points, difficulty_profile(w->difficulty)->score_multiplier);
    if (gained <= 0) return;
    w->score += gained;
    emit(w, EVT_SCORE_CHANGED, gained, x);
    for (int due = run_lives_due(w->score, &w->next_extra_life, tune.extra_life_every); due > 0; due--) {
        if (run_life_won(&w->lives, tune.lives_max)) emit(w, EVT_EXTRA_LIFE, 0, x);
    }
}

int world_wave_pods(int wave)
{
    int count = tune.pod_count_base + (SDL_max(wave, 1) - 1) * tune.pod_count_per_wave;
    return SDL_clamp(count, 1, SDL_min(tune.pod_count_max, POD_MAX));
}

int world_pods_alive(const World *w)
{
    int n = 0;
    for (int i = 0; i < POD_MAX; i++) n += w->pods[i].active;   /* a bool counts as 0 or 1 */
    return n;
}

int world_shot_limit(const World *w)
{
    return SDL_clamp(tune.player_shots + ship_def(w->ship)->extra_shots, 1, SHOT_MAX);
}

/* The ship at its starting place (bottom centre), invulnerable for 'invuln' seconds. */
static void spawn_player(World *w, float invuln)
{
    Player *p = &w->player;
    SDL_memset(p, 0, sizeof *p);   /* 'sizeof *p': the size of the Player it points at, not of the pointer */
    p->pos = p->prev_pos = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT - tune.player_zone_height * 0.35f);
    p->alive  = true;
    p->invuln = invuln;
}

static void start_wave(World *w, int wave)
{
    w->wave = wave;
    w->wave_life_lost = false;
    w->wave_misses = 0;
    /* CLASSIC plays the same waves every game: its randomness restarts from
     * the wave's number. The other modes carry on from the game's seed. */
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 1000u + (Uint64)wave, 1u);
    w->pods_to_spawn = world_wave_pods(wave);
    w->spawn_timer = 0.0f;
    set_phase(w, PHASE_WAVE_INTRO);
    emit(w, EVT_WAVE_STARTED, 0, (float)GAME_WIDTH * 0.5f);
}

void world_start(World *w, const GameSetup *setup)
{
    /* Copy the setup FIRST: 'setup' may point at w->setup itself ("play
     * again"), which the memset below would wipe. */
    GameSetup s = *setup;
    SDL_memset(w, 0, sizeof *w);
    w->setup      = s;
    w->mode       = s.mode;
    w->difficulty = s.difficulty;
    w->seed       = s.seed;
    w->demo       = s.demo;
    w->speed_percent = s.speed_percent > 0 ? s.speed_percent : 100;
    w->cheat_infinite_lives = s.infinite_lives;
    w->cheated    = s.infinite_lives || s.cheat_ship;
    w->ship       = (s.ship >= 0 && s.ship < SHIP_COUNT) ? s.ship : SHIP_BALANCED;
    w->lives      = difficulty_profile(w->difficulty)->lives;
    w->next_extra_life = tune.extra_life_every;
    run_combo_reset(&w->combo);
    w->shake_strength = 1.0f;
    rng_seed(&w->rng, s.seed, 1u);
    particles_init(&w->particles, s.seed ^ 0x5EEDull);   /* effects have their own randomness (render/particle.h) */
    spawn_player(w, 0.0f);
    emit(w, EVT_GAME_STARTED, 0, (float)GAME_WIDTH * 0.5f);
    start_wave(w, 1);
}

/* One pod of this wave arrives above the top edge, somewhere across the field. */
static void spawn_pod(World *w)
{
    for (int i = 0; i < POD_MAX; i++) {
        Pod *pod = &w->pods[i];
        if (pod->active) continue;
        const float margin = tune.pod_sway + tune.pod_size;   /* its whole sway stays on the screen */
        /* A compound literal assigns the WHOLE struct, so nothing of the pod
         * that used this slot before is left over. */
        *pod = (Pod){
            .active     = true,
            .home_x     = rng_float_range(&w->rng, margin, (float)GAME_WIDTH - margin),
            .sway_phase = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F),
            /* Later waves and harder levels sink faster (core/difficulty.h's curve). */
            .speed      = tune.pod_speed * (1.0f + tune.pod_speed_gain * wave_pressure(w->wave, w->difficulty))
                          * rng_float_range(&w->rng, 0.85f, 1.15f),
        };
        pod->pos = pod->prev_pos = vec2(pod->home_x + SDL_sinf(pod->sway_phase) * tune.pod_sway, -tune.pod_size);
        return;
    }
}

static void update_pods(World *w, float dt)
{
    for (int i = 0; i < POD_MAX; i++) {
        Pod *pod = &w->pods[i];
        if (!pod->active) continue;
        pod->prev_pos = pod->pos;
        pod->pos.y += pod->speed * dt;
        pod->pos.x  = pod->home_x + SDL_sinf(w->time * tune.pod_sway_speed + pod->sway_phase) * tune.pod_sway;
        if (pod->pos.y > (float)GAME_HEIGHT + tune.pod_size) {   /* off the bottom: round again from the top */
            pod->pos.y    = -tune.pod_size;
            pod->prev_pos = pod->pos;   /* (or the drawing would streak it up the whole screen for a frame) */
        }
    }
}

static void destroy_pod(World *w, Pod *pod)
{
    pod->active = false;
    particles_explosion(&w->particles, pod->pos, POD_SPARK);
    shake_add(&w->shake, tune.trauma_pod, 1.0f);
}

/* The index of a pod the shot's path of this tick (prev_pos up to pos)
 * passes through, or -1. The path is a short vertical line, so "near it" is
 * near in x and between its ends in y. */
static int pod_on_path(const World *w, const Shot *s)
{
    const float reach = tune.pod_hit_radius;
    for (int i = 0; i < POD_MAX; i++) {
        const Pod *pod = &w->pods[i];
        if (!pod->active) continue;
        if (SDL_fabsf(pod->pos.x - s->pos.x) <= reach && pod->pos.y >= s->pos.y - reach && pod->pos.y <= s->prev_pos.y + reach) return i;
    }
    return -1;
}

static void update_shots(World *w, float dt)
{
    const float speed = tune.shot_speed * ship_def(w->ship)->shot_speed;
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (!s->active) continue;
        s->prev_pos = s->pos;
        s->pos.y -= speed * dt;   /* up the screen: +y is down */
        int hit = pod_on_path(w, s);
        if (hit >= 0) {
            Pod *pod = &w->pods[hit];
            s->active = false;
            destroy_pod(w, pod);
            if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) emit(w, EVT_COMBO_CHANGED, w->combo.level, pod->pos.x);
            emit(w, EVT_POD_SHOT, w->combo.level, pod->pos.x);
            add_score(w, tune.score_pod * w->combo.level, pod->pos.x);
        } else if (s->pos.y < 0.0f) {
            s->active = false;
            w->wave_misses++;
            emit(w, EVT_SHOT_MISSED, 0, s->pos.x);
        }
    }
}

/* FIRE held: a shot leaves whenever one is allowed to. True if one did. */
static bool try_fire(World *w, const Input *in)
{
    Player *p = &w->player;
    if (!input_down(in, ACTION_FIRE) || p->fire_cooldown > 0.0f) return false;
    int flying = 0, slot = -1;
    for (int i = 0; i < SHOT_MAX; i++) {
        if (w->shots[i].active) flying++;
        else if (slot < 0) slot = i;
    }
    if (slot < 0 || flying >= world_shot_limit(w)) return false;
    Shot *s = &w->shots[slot];
    s->active = true;
    s->pos = s->prev_pos = vec2(p->pos.x, p->pos.y - tune.player_size * 0.5f);
    p->fire_cooldown = tune.player_fire_cooldown;
    return true;
}

static void update_player(World *w, const Input *in, float dt)
{
    Player *p = &w->player;
    p->prev_pos = p->pos;
    if (!p->alive) {
        p->dead_time += dt;
        return;
    }
    if (p->invuln > 0.0f) p->invuln -= dt;
    if (p->fire_cooldown > 0.0f) p->fire_cooldown -= dt;

    /* Diagonals aren't faster: a (1, 1) push is scaled back to length 1. */
    Vec2 move = vec2(in->move_x, in->move_y);
    float len = vec2_length(move);
    if (len > 1.0f) move = vec2_scale(move, 1.0f / len);
    const float speed = tune.player_speed * ship_def(w->ship)->speed;
    const float edge  = SDL_max(tune.player_edge_margin, tune.player_size * 0.5f);
    p->pos.x = clampf(p->pos.x + move.x * speed * dt, edge, (float)GAME_WIDTH - edge);
    p->pos.y = clampf(p->pos.y + move.y * speed * dt, (float)GAME_HEIGHT - tune.player_zone_height, (float)GAME_HEIGHT - edge);
    p->tilt += (move.x - p->tilt) * SDL_min(1.0f, tune.player_tilt_rate * dt);

    if (try_fire(w, in)) {
        particles_muzzle_flash(&w->particles, vec2(p->pos.x, p->pos.y - tune.player_size * 0.5f), SHOT_SPARK);
        emit(w, EVT_SHOT_FIRED, 0, p->pos.x);
    }
}

static void kill_player(World *w)
{
    Player *p = &w->player;
    p->alive = false;
    p->dead_time = 0.0f;
    for (int i = 0; i < SHOT_MAX; i++) w->shots[i].active = false;
    w->wave_life_lost = true;
    combo_break(w);
    if (!w->cheat_infinite_lives) w->lives--;
    particles_player_explosion(&w->particles, p->pos);
    shake_add(&w->shake, tune.trauma_death, 1.0f);
    emit(w, EVT_PLAYER_HIT, 0, p->pos.x);
}

/* A pod touching the ship destroys both (unless the ship is invulnerable). */
static void check_player_hit(World *w)
{
    const Player *p = &w->player;
    if (!p->alive || p->invuln > 0.0f || w->cheat_immortal) return;
    const float reach = tune.player_hit_radius * ship_def(w->ship)->hit_radius;
    for (int i = 0; i < POD_MAX; i++) {
        Pod *pod = &w->pods[i];
        if (!pod->active || vec2_length(vec2_sub(pod->pos, p->pos)) > reach) continue;
        destroy_pod(w, pod);
        kill_player(w);
        return;
    }
}

/* After the explosion: the next ship, or game over on the last life. */
static void update_dead_player(World *w)
{
    if (w->player.alive || w->player.dead_time < tune.player_dead_time) return;
    if (w->lives <= 0) {
        set_phase(w, PHASE_GAME_OVER);
        emit(w, EVT_GAME_OVER, 0, (float)GAME_WIDTH * 0.5f);
        return;
    }
    spawn_player(w, difficulty_profile(w->difficulty)->respawn_invuln);
}

static void update_playing(World *w, const Input *in, float dt)
{
    w->spawn_timer -= dt;
    if (w->pods_to_spawn > 0 && w->spawn_timer <= 0.0f) {
        spawn_pod(w);
        w->pods_to_spawn--;
        w->spawn_timer = tune.pod_spawn_gap;
    }
    update_player(w, in, dt);
    update_shots(w, dt);
    update_pods(w, dt);
    check_player_hit(w);
    update_dead_player(w);
    if (w->phase != PHASE_PLAYING) return;   /* game over */

    if (w->player.alive && w->pods_to_spawn == 0 && world_pods_alive(w) == 0) {
        emit(w, EVT_WAVE_CLEARED, 0, (float)GAME_WIDTH * 0.5f);
        add_score(w, tune.wave_clear_bonus * w->wave, (float)GAME_WIDTH * 0.5f);
        set_phase(w, PHASE_WAVE_CLEAR);
    }
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->time       += dt;
    w->phase_time += dt;
    shake_decay(&w->shake, tune.trauma_decay, dt);
    if (run_combo_tick(&w->combo, dt)) emit(w, EVT_COMBO_CHANGED, 1, w->player.pos.x);   /* too slow: back to 1 */
    particles_update(&w->particles, dt);

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
        update_player(w, in, dt);   /* move and fire while waiting */
        update_shots(w, dt);
        if (w->phase_time >= tune.wave_intro_time) set_phase(w, PHASE_PLAYING);
        break;
    case PHASE_PLAYING:
        update_playing(w, in, dt);
        break;
    case PHASE_WAVE_CLEAR:
        update_player(w, in, dt);
        update_shots(w, dt);
        if (w->phase_time >= tune.wave_clear_time) start_wave(w, w->wave + 1);
        break;
    case PHASE_GAME_OVER:
        /* FIRE plays again (after a moment, so a held FIRE can't skip the
         * screen): the same setup with the next seed. */
        if (w->phase_time >= tune.game_over_input_delay && input_pressed(in, ACTION_FIRE)) {
            GameSetup again = w->setup;
            int hi = w->hi_score;
            float shake = w->shake_strength;
            /* (The Daily run is the SAME run all day: its seed stays.) */
            if (w->mode != MODE_DAILY) again.seed = w->seed * 6364136223846793005ull + 1442695040888963407ull;
            world_start(w, &again);
            w->hi_score = hi;
            w->shake_strength = shake;
        }
        break;
    }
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
    /* Calm between waves; full on the last life; in between, rising with the wave. */
    if (w->phase != PHASE_PLAYING) return 0.3f;
    if (w->lives <= 1) return 1.0f;
    return SDL_min(1.0f, 0.5f + 0.5f * wave_pressure(w->wave, w->difficulty));
}

void world_apply_autofire(const World *w, Input *in)
{
    if (w->phase == PHASE_GAME_OVER) return;   /* there FIRE means "play again": never pressed for you */
    input_autofire(in, ACTION_FIRE, false);   /* held; pressed on the tick it goes down */
}

/* ---- Dev cheats ----------------------------------------------------------- */

void world_cheat_set_infinite_lives(World *w, bool on)
{
    run_cheat_switch(&w->cheat_infinite_lives, &w->cheated, on);   /* switching it off again doesn't un-cheat the run */
}

void world_cheat_set_immortal(World *w, bool on)
{
    run_cheat_switch(&w->cheat_immortal, &w->cheated, on);
}

void world_cheat_clear_wave(World *w)
{
    if (w->phase != PHASE_PLAYING) return;
    w->cheated = true;
    for (int i = 0; i < POD_MAX; i++) {
        if (w->pods[i].active) destroy_pod(w, &w->pods[i]);
    }
    w->pods_to_spawn = 0;   /* the next tick finds the field empty and ends the wave */
}

int world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return w->wave;
    w->cheated = true;
    for (int i = 0; i < POD_MAX; i++) w->pods[i].active = false;
    start_wave(w, w->wave + 1);
    return w->wave;   /* the wave it is at now (app_skip_to_wave) */
}
