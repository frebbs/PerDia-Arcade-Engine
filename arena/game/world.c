/* =============================================================================
 * game/world.c: the arena's flow, the player and the shots (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game:
 *   the figure walks, jumps and turns its gun -> FIRE sends shots the way
 *   the gun points -> shots fly and hit enemies or the land -> the camera
 *   follows him and the land's window slides with it -> the wave's
 *   enemies arrive and move (world_enemies.c) -> one touching the figure
 *   costs a life -> pickups fall and are taken -> the wave is cleared when
 *   no enemy is left.
 * The rules never play a sound or draw: they EMIT events (core/events.h) and
 * spawn particles; the engine's listeners and world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"
#include "game/game_info.h"   /* world_score_run, world_score_best: the score hooks */
#include "game/world_internal.h"

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

static const Color SHOT_SPARK = { 0.3f, 0.9f, 1.0f, 1.0f };   /* effect colour (art direction: colours stay in code) */

void world_emit(World *w, EventType type, int value, float x)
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

/* The combo (systems/run.h): each enemy shot within tune.combo_window of
 * the last raises the multiplier by one (up to tune.combo_max); waiting too
 * long, or losing a life, drops it back to 1. */
void world_combo_hit(World *w, float x)
{
    if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) world_emit(w, EVT_COMBO_CHANGED, w->combo.level, x);
}

static void combo_break(World *w)
{
    if (run_combo_break(&w->combo)) world_emit(w, EVT_COMBO_CHANGED, 1, w->player.body.pos.x);
}

void world_add_score(World *w, int points, float x)
{
    const int gained = run_points(points, difficulty_profile(w->difficulty)->score_multiplier);
    if (gained <= 0) return;
    w->score += gained;
    world_emit(w, EVT_SCORE_CHANGED, gained, x);
    for (int due = run_lives_due(w->score, &w->next_extra_life, tune.extra_life_every); due > 0; due--) {
        if (run_life_won(&w->lives, tune.lives_max)) world_emit(w, EVT_EXTRA_LIFE, 0, x);   /* one event for each life */
    }
}

float world_player_height(const World *w)
{
    return tune.player_size * ship_def(w->ship)->draw_scale;
}

int world_shot_limit(const World *w)
{
    const int rapid = w->player.weapon == WEAPON_RAPID ? tune.rapid_extra_shots : 0;
    return SDL_clamp(tune.player_shots + ship_def(w->ship)->extra_shots + rapid, 1, SHOT_MAX);
}

int world_shots_active(const World *w)
{
    int n = 0;
    for (int i = 0; i < SHOT_MAX; i++) n += w->shots[i].active;   /* a bool counts as 0 or 1 */
    return n;
}

const char *weapon_name(Weapon weapon)
{
    switch (weapon) {
    case WEAPON_SPREAD: return "SPREAD";
    case WEAPON_RAPID:  return "RAPID";
    case WEAPON_PLAIN:
    default:            return "";
    }
}

GroundBodyMove world_body_move(float feet)
{
    /* A compound literal with named fields: the ones not named are zero. */
    return (GroundBodyMove){
        .gravity = tune.gravity, .max_fall = tune.fall_speed_max, .max_climb = tune.ground_max_climb, .snap = tune.ground_snap,
        .feet = feet, .min_x = tune.player_edge_margin, .max_x = 1.0e9f,   /* the world starts at x = 0 and has no far end */
    };
}

/* The land: generated chunk by chunk from the tuning file's numbers and a
 * seed (physics/landgen.h). CLASSIC is the same world every game; the other
 * modes take the game's seed. The window starts at the start of the world. */
static void build_ground(World *w)
{
    const float base = (float)GAME_HEIGHT - tune.ground_base;
    w->land = (LandRules){
        .seed = w->mode == MODE_CLASSIC ? 1u : w->seed, .base_y = base,
        .hill_height = tune.land_hill_height, .plateau_height = tune.land_plateau_height,
        .gap_width = tune.land_gap_width, .water_depth = tune.land_water_depth,
        .flat_weight = tune.land_flat_weight, .hill_weight = tune.land_hill_weight,
        .plateau_weight = tune.land_plateau_weight, .pool_weight = tune.land_pool_weight,
        .bridge_chance = tune.land_bridge_chance,
    };
    ground_init(&w->ground, tune.land_spacing, 0.0f, base, 30.0f);
    land_fill(&w->ground, &w->land, 0);
}

/* The camera's place for a figure at 'x': a little ahead of him the way the
 * gun points, at the middle of the screen's height (the world is one screen
 * tall), and never showing anything left of the start of the world. */
static void aim_camera(World *w, float rate, float dt)
{
    const Player *p = &w->player;
    w->camera.zoom = tune.camera_zoom;
    camera_follow(&w->camera, vec2(p->body.pos.x + p->aim.x * tune.camera_lead, w->camera.pos.y), rate, dt);
    /* Zoomed out (tune.camera_zoom below 1) the view is taller than the
     * world: its BOTTOM edge is kept on the world's, so the extra is sky. */
    Vec2 view_min, view_max;
    camera_view(&w->camera, &view_min, &view_max);
    const float half_w = (view_max.x - view_min.x) * 0.5f, half_h = (view_max.y - view_min.y) * 0.5f;
    w->camera.pos.x = SDL_max(w->camera.pos.x, half_w);           /* never left of the start of the world */
    w->camera.pos.y = (float)GAME_HEIGHT - half_h;
    /* The land's window slides along with the view; when it has moved, the
     * objects of the chunks now in it are put in again. */
    if (land_follow(&w->ground, &w->land, w->camera.pos.x)) world_place_objects(w);
}

/* The figure at world x 'x', gun to the right, invulnerable for 'invuln'
 * seconds. 'drop': in the air, to fall onto the land (how a game starts);
 * otherwise standing on the land there (how he comes back). */
static void spawn_player(World *w, float x, float invuln, bool drop)
{
    Player *p = &w->player;
    SDL_memset(p, 0, sizeof *p);   /* 'sizeof *p': the size of the Player it points at, not of the pointer */
    const float standing = ground_y_at(&w->ground, x) - world_player_height(w) * 0.5f;
    p->body.pos = p->body.prev_pos = vec2(x, drop ? (float)GAME_HEIGHT * 0.5f : standing);
    p->body.on_ground = !drop;
    p->aim    = vec2(1.0f, 0.0f);
    p->alive  = true;
    p->invuln = invuln;
    p->safe_x = x;
    p->mouse_idle = 1.0e9f;        /* the mouse aims only once it has been used */
}

static void start_wave(World *w, int wave)
{
    w->wave = wave;
    w->wave_life_lost = false;
    w->wave_misses = 0;
    /* CLASSIC plays the same waves every game: its randomness restarts from
     * the wave's number. The other modes carry on from the game's seed. */
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 1000u + (Uint64)wave, 1u);
    enemies_start_wave(w);
    set_phase(w, PHASE_WAVE_INTRO);
    world_emit(w, EVT_WAVE_STARTED, 0, (float)GAME_WIDTH * 0.5f);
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
    worldchanges_init(&w->changes, WORLDCHANGES_FORGET_FARTHEST);   /* a new game: the land as the seed made it */
    w->shake_strength = 1.0f;
    rng_seed(&w->rng, s.seed, 1u);
    particles_init(&w->particles, s.seed ^ 0x5EEDull);   /* effects have their own randomness (render/particle.h) */
    build_ground(w);
    spawn_player(w, tune.player_start_x, 0.0f, true);
    camera_init(&w->camera, vec2(tune.player_start_x, (float)GAME_HEIGHT * 0.5f));
    aim_camera(w, 1.0e9f, 1.0f);   /* (a huge rate: straight to its place, no gliding in from elsewhere) */
    world_place_objects(w);
    w->camera.prev_pos = w->camera.pos;
    world_emit(w, EVT_GAME_STARTED, 0, (float)GAME_WIDTH * 0.5f);
    start_wave(w, 1);
}

/* Puts a shot into a free slot, leaving the muzzle 'angle' radians off the
 * gun's direction (positive = clockwise on screen). False: the pool is full. */
static bool launch_shot(World *w, float angle, bool counts)
{
    const Player *p = &w->player;
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (s->active) continue;
        /* Turning a direction by an angle: the standard rotation (cos, sin). */
        const float c = SDL_cosf(angle), sn = SDL_sinf(angle);
        /* A compound literal assigns the WHOLE struct, so nothing of the
         * shot that used this slot before is left over. */
        *s = (Shot){ .active = true, .counts = counts, .dir = vec2(p->aim.x * c - p->aim.y * sn, p->aim.x * sn + p->aim.y * c) };
        s->pos = s->prev_pos = figure_muzzle(p->body.pos, world_player_height(w), p->aim);
        return true;
    }
    return false;
}

/* FIRE (or the left mouse button) held: shots leave the gun whenever they
 * are allowed to. True if they did. */
static bool try_fire(World *w, const Input *in)
{
    Player *p = &w->player;
    const bool trigger = input_down(in, ACTION_FIRE) || in->mouse_down[INPUT_MOUSE_LEFT];
    if (!trigger || p->fire_cooldown > 0.0f) return false;
    int aimed = 0;   /* only AIMED shots count against the limit: a SPREAD's side shots fly off for a long time */
    for (int i = 0; i < SHOT_MAX; i++) aimed += w->shots[i].active && w->shots[i].counts;
    if (aimed >= world_shot_limit(w) || !launch_shot(w, 0.0f, true)) return false;
    if (p->weapon == WEAPON_SPREAD) {   /* (a full pool just means fewer side shots this time) */
        launch_shot(w, -tune.spread_angle, false);
        launch_shot(w, tune.spread_angle, false);
    }
    p->fire_cooldown = tune.player_fire_cooldown * (p->weapon == WEAPON_RAPID ? tune.rapid_cooldown : 1.0f);
    return true;
}

static void update_player(World *w, const Input *in, float dt)
{
    Player *p = &w->player;
    if (!p->alive) {
        p->body.prev_pos = p->body.pos;
        p->dead_time += dt;
        return;
    }
    if (p->invuln > 0.0f) p->invuln -= dt;
    if (p->fire_cooldown > 0.0f) p->fire_cooldown -= dt;
    if (p->weapon != WEAPON_PLAIN && (p->weapon_time -= dt) <= 0.0f) {   /* the timed weapon runs out */
        world_emit(w, EVT_WEAPON_ENDED, (int)p->weapon, p->body.pos.x);
        p->weapon = WEAPON_PLAIN;
    }

    /* The push from the keys or the stick, at most length 1. */
    Vec2 push = vec2(in->move_x, in->move_y);
    float len = vec2_length(push);
    if (len > 1.0f) {
        push = vec2_scale(push, 1.0f / len);
        len = 1.0f;
    }
    /* THE GUN. While the mouse is in use (it moved or clicked a moment ago)
     * the gun points at it, at any angle, and the keys only walk: so he can
     * back away while firing forward. Otherwise it points the way of the
     * push (eight ways on a keyboard), and stays there with nothing pushed. */
    p->mouse_idle = (in->mouse_moved || in->mouse_down[INPUT_MOUSE_LEFT]) ? 0.0f : p->mouse_idle + dt;
    p->mouse_aim = in->mouse_seen && p->mouse_idle < tune.mouse_aim_hold;
    if (p->mouse_aim) {
        p->cursor = camera_to_world(&w->camera, vec2(in->mouse_x, in->mouse_y));
        const Vec2 to = vec2_sub(p->cursor, p->body.pos);
        const float far = vec2_length(to);
        if (far > 1.0f) p->aim = vec2_scale(to, 1.0f / far);
    } else if (len > 0.1f) {
        p->aim = vec2_scale(push, 1.0f / len);
    }

    /* Left and right walk. JUMP jumps, but only from the ground and only on
     * a FRESH press (input_pressed: holding it does not bounce him). Gravity
     * and the land do the rest (physics/ground.h). */
    const float height = world_player_height(w);
    p->body.vel.x = push.x * tune.player_speed * ship_def(w->ship)->speed;
    if (input_pressed(in, ACTION_JUMP) && p->body.on_ground) p->body.vel.y = -tune.player_jump_speed;
    GroundBodyMove move = world_body_move(height * 0.5f);
    ground_body_step(&p->body, &w->ground, &move, dt);
    blocks_collide(&w->objects, &p->body, height * 0.18f, height * 0.5f, height * 0.5f);   /* crates stop him; he stands on them and on platforms */
    const float walked = SDL_fabsf(p->body.pos.x - p->body.prev_pos.x);
    p->moving = walked > 0.01f && p->body.on_ground;
    if (p->moving) p->stride += walked * tune.player_stride;   /* legs swing by the ground really covered */
    /* Standing on land or a bridge: remember the place. In the water: a life
     * is lost (whatever protects him from enemies) and he comes back there. */
    if (p->body.on_ground && ground_kind_at(&w->ground, p->body.pos.x) != GROUND_WATER) p->safe_x = p->body.pos.x;
    if (p->body.in_water) {
        particles_sparks(&w->particles, vec2(p->body.pos.x, w->ground.water_y), SHOT_SPARK, 14, -1.0f);   /* a splash */
        world_kill_player(w, true);
        return;
    }

    if (try_fire(w, in)) {
        particles_sparks(&w->particles, figure_muzzle(p->body.pos, height, p->aim), SHOT_SPARK, 4, 0.0f);
        world_emit(w, EVT_SHOT_FIRED, (int)p->weapon, p->body.pos.x);
    }
}

/* A shot is gone without hitting an enemy: an aimed one is a miss. */
static void retire_shot(World *w, Shot *s)
{
    s->active = false;
    if (!s->counts) return;
    w->wave_misses++;
    world_emit(w, EVT_SHOT_MISSED, 0, s->pos.x);
}

static void update_shots(World *w, float dt)
{
    const float speed = tune.shot_speed * ship_def(w->ship)->shot_speed;
    const float margin = tune.shot_length;   /* gone once its whole streak has left the view */
    Vec2 view_min, view_max;
    camera_view(&w->camera, &view_min, &view_max);
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (!s->active) continue;
        s->prev_pos = s->pos;
        s->pos = vec2_add(s->pos, vec2_scale(s->dir, speed * dt));
        int hit = enemy_on_path(w, s->prev_pos, s->pos);
        const int object = blocks_on_path(&w->objects, s->prev_pos, s->pos);
        if (hit >= 0) {
            s->active = false;
            enemy_destroy(w, hit, true);
        } else if (object >= 0) {                                      /* a crate breaks (a hit); a platform stops it (a miss) */
            if (object_shot(w, object)) s->active = false;
            else retire_shot(w, s);
        } else if (s->pos.y >= ground_y_at(&w->ground, s->pos.x)) {   /* into the land */
            particles_sparks(&w->particles, s->pos, SHOT_SPARK, 3, -1.0f);
            retire_shot(w, s);
        } else if (s->pos.x < view_min.x - margin || s->pos.x > view_max.x + margin || s->pos.y < view_min.y - margin) {
            retire_shot(w, s);
        }
    }
}

void world_kill_player(World *w, bool drowned)
{
    Player *p = &w->player;
    if (!p->alive) return;
    if (!drowned && (p->invuln > 0.0f || w->cheat_immortal)) return;
    if (drowned && w->cheat_immortal) {   /* the dev cheat: no life lost, but he still has to get out of the water */
        const float back = p->safe_x;
        spawn_player(w, back, 0.0f, false);
        return;
    }
    p->alive = false;
    p->dead_time = 0.0f;
    p->weapon = WEAPON_PLAIN;      /* a timed weapon is lost with the life */
    w->wave_life_lost = true;
    combo_break(w);
    if (!w->cheat_infinite_lives) w->lives--;
    particles_player_explosion(&w->particles, p->body.pos);
    shake_add(&w->shake, tune.trauma_death, 1.0f);
    world_emit(w, EVT_PLAYER_HIT, 0, p->body.pos.x);
}

/* After the explosion: the next figure, or game over on the last life.
 * Called in every phase the figure can die in (he can walk into water while
 * "GET READY" or "WAVE CLEAR" shows, not only while playing). */
static void update_dead_player(World *w)
{
    if (w->player.alive || w->player.dead_time < tune.player_dead_time) return;
    if (w->lives <= 0) {
        set_phase(w, PHASE_GAME_OVER);
        world_emit(w, EVT_GAME_OVER, 0, (float)GAME_WIDTH * 0.5f);
        return;
    }
    const float back = w->player.safe_x;   /* read it before spawn_player wipes the Player */
    spawn_player(w, back, difficulty_profile(w->difficulty)->respawn_invuln, false);
}

static void update_playing(World *w, const Input *in, float dt)
{
    update_player(w, in, dt);
    update_shots(w, dt);
    enemies_update(w, dt);
    pickups_update(w, dt);
    update_dead_player(w);
    if (w->phase != PHASE_PLAYING) return;   /* game over */

    if (w->player.alive && w->enemies_to_spawn == 0 && world_enemies_alive(w) == 0) {
        world_emit(w, EVT_WAVE_CLEARED, 0, (float)GAME_WIDTH * 0.5f);
        world_add_score(w, tune.wave_clear_bonus * w->wave, (float)GAME_WIDTH * 0.5f);
        set_phase(w, PHASE_WAVE_CLEAR);
    }
}

void world_update(World *w, const Input *in, float dt)
{
    events_clear(&w->events);
    w->time       += dt;
    w->phase_time += dt;
    shake_decay(&w->shake, tune.trauma_decay, dt);
    if (run_combo_tick(&w->combo, dt)) world_emit(w, EVT_COMBO_CHANGED, 1, w->player.body.pos.x);   /* too slow: back to 1 */
    particles_update(&w->particles, dt);
    if (w->phase != PHASE_GAME_OVER && w->player.alive) aim_camera(w, tune.camera_rate, dt);
    else w->camera.prev_pos = w->camera.pos;   /* standing still: nothing to glide between */

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
        update_player(w, in, dt);   /* walk and fire while "GET READY" shows */
        update_shots(w, dt);
        pickups_update(w, dt);
        update_dead_player(w);
        /* (Checked again: update_dead_player may just have ended the game.) */
        if (w->phase == PHASE_WAVE_INTRO && w->phase_time >= tune.wave_intro_time) set_phase(w, PHASE_PLAYING);
        break;
    case PHASE_PLAYING:
        update_playing(w, in, dt);
        break;
    case PHASE_WAVE_CLEAR:
        update_player(w, in, dt);
        update_shots(w, dt);
        pickups_update(w, dt);
        update_dead_player(w);
        /* The next wave waits for a figure to be standing: one lost here is
         * replaced first, and on the last life the game ends on this wave. */
        if (w->phase == PHASE_WAVE_CLEAR && w->player.alive && w->phase_time >= tune.wave_clear_time) start_wave(w, w->wave + 1);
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
    enemies_clear(w, true);
    w->enemies_to_spawn = 0;   /* the next tick finds the field empty and ends the wave */
}

int world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return w->wave;
    w->cheated = true;
    enemies_clear(w, false);
    start_wave(w, w->wave + 1);
    return w->wave;   /* the wave it is at now (app_skip_to_wave) */
}
