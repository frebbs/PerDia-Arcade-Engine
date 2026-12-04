/* =============================================================================
 * game/world.c: the rules of the rooms game (see world.h)
 *
 * Every tick runs the same steps in the same order, so a seed and the
 * inputs always replay the same game:
 *   the hero walks (the walls stop him) and turns -> FIRE sends a shot the
 *   way he faces -> shots fly and hit crawlers or walls -> the crawlers
 *   come for him round the walls -> one touching him costs a life -> the
 *   room is cleared when none is left.
 * The rules never play a sound or draw: they EMIT events (core/events.h) and
 * spawn particles; the engine's listeners and world_draw.c do the rest.
 * ============================================================================= */

#include "game/world.h"
#include "game/game_info.h"   /* world_score_run, world_score_best: the score hooks */

#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"

/* Effect colours (art direction: colours stay in code). */
static const Color SHOT_SPARK  = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color ENEMY_SPARK = { 1.0f, 0.3f, 0.85f, 1.0f };

/* The rooms, as text (physics/tilemap.h): '#' is a wall, '.' floor, 'P'
 * where the hero starts. Design, so they are here in code. An array of
 * arrays of strings: LAYOUTS[layout][row] is one row's text. */
static const char *const LAYOUTS[ROOM_LAYOUTS][ROOM_ROWS] = {
    {   /* 0: four pillars */
        "################################",
        "#..............................#",
        "#..............................#",
        "#.....##................##.....#",
        "#.....##................##.....#",
        "#..............................#",
        "#..............................#",
        "#..............................#",
        "#...............P..............#",
        "#..............................#",
        "#..............................#",
        "#..............................#",
        "#.....##................##.....#",
        "#.....##................##.....#",
        "#..............................#",
        "#..............................#",
        "################################",
    },
    {   /* 1: two long walls and a block */
        "################################",
        "#.........#....................#",
        "#.........#....................#",
        "#.........#....................#",
        "#.........#...#####............#",
        "#.........#....................#",
        "#.........#....................#",
        "#..............................#",
        "#...............P..............#",
        "#..............................#",
        "#....................#.........#",
        "#....................#.........#",
        "#............######..#.........#",
        "#....................#.........#",
        "#....................#.........#",
        "#....................#.........#",
        "################################",
    },
    {   /* 2: a ring with four gates */
        "################################",
        "#..............................#",
        "#..............................#",
        "#..............................#",
        "#.......######....######.......#",
        "#.......#..............#.......#",
        "#.......#..............#.......#",
        "#..............................#",
        "#...............P..............#",
        "#..............................#",
        "#.......#..............#.......#",
        "#.......#..............#.......#",
        "#.......######....######.......#",
        "#..............................#",
        "#..............................#",
        "#..............................#",
        "################################",
    },
};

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

/* The combo (systems/run.h): each crawler shot within tune.combo_window of
 * the last raises the multiplier by one (up to tune.combo_max); waiting too
 * long, or losing a life, drops it back to 1. */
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

int world_shot_limit(const World *w)
{
    return SDL_clamp(tune.player_shots + ship_def(w->ship)->extra_shots, 1, SHOT_MAX);
}

int world_shots_active(const World *w)
{
    int n = 0;
    for (int i = 0; i < SHOT_MAX; i++) n += w->shots[i].active;   /* a bool counts as 0 or 1 */
    return n;
}

int world_wave_enemies(int wave)
{
    int count = tune.enemy_count_base + (SDL_max(wave, 1) - 1) * tune.enemy_count_per_wave;
    return SDL_clamp(count, 1, SDL_min(tune.enemy_count_max, ENEMY_MAX));
}

int world_enemies_alive(const World *w)
{
    int n = 0;
    for (int i = 0; i < ENEMY_MAX; i++) n += w->enemies[i].active;
    return n;
}

int world_room_layout(int wave)
{
    return (SDL_max(wave, 1) - 1) % ROOM_LAYOUTS;   /* the three in turn */
}

/* Half the side of the square that stands for the hero against the walls. */
static float player_half(const World *w)
{
    return tune.player_size * ship_def(w->ship)->draw_scale * 0.5f;
}

bool world_spawn_enemy(World *w, Vec2 pos)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (e->active) continue;
        /* A compound literal assigns the WHOLE struct: nothing of the
         * crawler that used this slot before is left over. */
        *e = (Enemy){ .active = true, .pos = pos, .prev_pos = pos, .phase = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F) };
        return true;
    }
    return false;
}

/* The hero on the room's start mark, facing right, invulnerable for 'invuln' seconds. */
static void spawn_player(World *w, float invuln)
{
    Player *p = &w->player;
    SDL_memset(p, 0, sizeof *p);   /* 'sizeof *p': the size of the Player it points at, not of the pointer */
    if (!tilemap_find(&w->room, 'P', &p->pos)) p->pos = vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f);
    p->prev_pos = p->pos;
    p->aim    = vec2(1.0f, 0.0f);
    p->alive  = true;
    p->invuln = invuln;
    p->mouse_idle = 1.0e9f;        /* the mouse turns him only once it has been used */
}

int world_chests_left(const World *w)
{
    int n = 0;
    for (int row = 0; row < w->room.rows; row++) {
        for (int col = 0; col < w->room.cols; col++) {
            const char what = tilemap_get(&w->room, col, row);
            n += what == 'C' || what == 'G';
        }
    }
    return n;
}

InventoryBar world_inventory_bar(void)
{
    return (InventoryBar){ .anchor = (HudAnchor)tune.inventory_anchor, .margin_x = 24.0f, .margin_y = 24.0f,
                           .slot = tune.inventory_slot, .gap = tune.inventory_slot * 0.15f, .slots = 4 };
}

const char *world_thing_name(char cell)
{
    switch (cell) {
    case 'C': return "CHEST";
    case 'G': return "LOCKED CHEST";
    case 'K': return "KEY";
    default:  return NULL;
    }
}

/* The map of wave 'wave'. CLASSIC: one of the hand-made rooms, one screen
 * big. The other modes: rooms and corridors generated from the game's seed
 * and the wave's number (physics/mapgen.h), several screens big, with the
 * hero's mark in the first room and a chest ('C') in every other one. With
 * three rooms or more, the last room's chest is LOCKED ('G') and the second
 * room holds its key ('K'). */
static void build_map(World *w, int wave)
{
    inventory_clear(&w->carried);   /* nothing is carried from one map to the next */
    w->thing_col = w->thing_row = -1;
    w->generated = w->mode != MODE_CLASSIC;
    w->room_count = 0;
    if (!w->generated) {
        tilemap_from_text(&w->room, LAYOUTS[world_room_layout(wave)], ROOM_ROWS, tune.room_cell,
                          vec2(0.0f, (float)GAME_HEIGHT - (float)ROOM_ROWS * tune.room_cell));
        return;
    }
    const MapRules rules = {
        .seed = w->seed ^ ((Uint64)wave * 0x9E3779B97F4A7C15ull),
        .cols = tune.map_cols, .rows = tune.map_rows, .rooms = SDL_min(tune.map_rooms_base + wave, MAP_ROOMS_MAX),
        .room_min = tune.map_room_min, .room_max = tune.map_room_max, .corridor = tune.map_corridor,
    };
    w->room_count = map_generate(&w->room, &rules, tune.room_cell, vec2(0.0f, 0.0f), w->rooms);
    int col = 0, row = 0;
    if (tilemap_cell_at(&w->room, map_room_center(&w->room, &w->rooms[0]), &col, &row)) tilemap_set(&w->room, col, row, 'P');
    for (int i = 1; i < w->room_count; i++) tilemap_set(&w->room, w->rooms[i].col + 1, w->rooms[i].row + 1, 'C');   /* a chest near a corner */
    if (w->room_count >= 3) {
        const MapRoom *last = &w->rooms[w->room_count - 1], *second = &w->rooms[1];   /* borrowed looks into w->rooms */
        tilemap_set(&w->room, last->col + 1, last->row + 1, 'G');
        tilemap_set(&w->room, second->col + second->cols - 2, second->row + second->rows - 2, 'K');   /* the corner opposite that room's chest */
    }
}

/* A floor cell for a crawler to start on. On a generated map: somewhere in
 * a room other than the hero's (or anywhere, if the map has only one). On
 * a hand-made room: anywhere. */
static Vec2 crawler_start(World *w)
{
    if (w->generated && w->room_count > 1) {
        const MapRoom *room = &w->rooms[rng_range(&w->rng, 1, w->room_count)];
        return tilemap_cell_center(&w->room, room->col + rng_range(&w->rng, 0, room->cols), room->row + rng_range(&w->rng, 0, room->rows));
    }
    return tilemap_cell_center(&w->room, rng_range(&w->rng, 1, w->room.cols - 1), rng_range(&w->rng, 1, w->room.rows - 1));
}

/* The camera's place: on a generated map it follows the hero and stops at
 * the map's edges; a hand-made room fills the screen, so it stays put. */
static void aim_camera(World *w, float rate, float dt)
{
    if (!w->generated) {
        camera_init(&w->camera, vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f));
        return;
    }
    const Tilemap *m = &w->room;
    camera_follow(&w->camera, w->player.pos, rate, dt);
    camera_clamp(&w->camera, m->origin, vec2(m->origin.x + (float)m->cols * m->cell, m->origin.y + (float)m->rows * m->cell));
}

/* Opens room 'wave': its map, the hero on his mark, and its crawlers on
 * floor cells away from him. */
static void start_wave(World *w, int wave)
{
    w->wave = wave;
    w->wave_life_lost = false;
    w->wave_misses = 0;
    /* CLASSIC puts the crawlers in the same places every game: its
     * randomness restarts from the room's number. The other modes carry on
     * from the game's seed. */
    if (w->mode == MODE_CLASSIC) rng_seed(&w->rng, 1000u + (Uint64)wave, 1u);
    build_map(w, wave);
    for (int i = 0; i < SHOT_MAX; i++) w->shots[i].active = false;
    for (int i = 0; i < ENEMY_MAX; i++) w->enemies[i].active = false;
    spawn_player(w, w->player.invuln);
    w->to_hero.valid = false;      /* built on the first tick (update_flow) */
    camera_init(&w->camera, w->player.pos);
    aim_camera(w, 1.0e9f, 1.0f);   /* (a huge rate: straight to its place) */
    w->camera.prev_pos = w->camera.pos;
    int placed = 0;
    const int wanted = world_wave_enemies(wave);
    for (int tries = 0; tries < 4000 && placed < wanted; tries++) {
        const Vec2 at = crawler_start(w);
        int col = 0, row = 0;
        if (!tilemap_cell_at(&w->room, at, &col, &row) || tilemap_get(&w->room, col, row) != '.') continue;   /* plain floor only: not a wall, the hero's mark or a chest */
        if (vec2_length(vec2_sub(at, w->player.pos)) < tune.enemy_start_distance) continue;
        placed += world_spawn_enemy(w, at);
    }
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
    emit(w, EVT_GAME_STARTED, 0, (float)GAME_WIDTH * 0.5f);
    start_wave(w, 1);
}

/* FIRE (or the right mouse button) held: a shot leaves the way the hero
 * faces whenever one is allowed to. */
static bool try_fire(World *w, const Input *in)
{
    Player *p = &w->player;
    const bool trigger = input_down(in, ACTION_FIRE) || in->mouse_down[INPUT_MOUSE_RIGHT];
    if (!trigger || p->fire_cooldown > 0.0f) return false;
    if (world_shots_active(w) >= world_shot_limit(w)) return false;
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (s->active) continue;
        *s = (Shot){ .active = true, .dir = p->aim };
        s->pos = s->prev_pos = hero_muzzle(p->pos, player_half(w) * 2.0f, p->aim);
        p->fire_cooldown = tune.player_fire_cooldown;
        return true;
    }
    return false;
}

/* The mouse this tick: where it points on the map, whether it is turning
 * the hero, and a fresh LEFT click on open floor as a place to walk to. */
static void use_mouse(World *w, const Input *in)
{
    Player *p = &w->player;
    const bool used = in->mouse_moved || in->mouse_down[INPUT_MOUSE_LEFT] || in->mouse_down[INPUT_MOUSE_RIGHT];
    p->mouse_idle = used ? 0.0f : p->mouse_idle + GAME_TICK_DT;
    p->mouse_aim = in->mouse_seen && p->mouse_idle < tune.mouse_aim_hold;
    if (!in->mouse_seen) return;
    p->cursor = camera_to_world(&w->camera, vec2(in->mouse_x, in->mouse_y));
    /* A click on the row of carried things is about that thing, not a place to walk to. */
    const InventoryBar bar = world_inventory_bar();
    const int slot = w->generated ? inventory_slot_at(&bar, vec2(in->mouse_x, in->mouse_y)) : -1;
    if (slot >= 0) {
        if (in->mouse_pressed[INPUT_MOUSE_LEFT] && slot < w->carried.count && w->carried.items[slot] == ITEM_KEY) {
            speech_say(&w->said, "A KEY. IT MUST OPEN SOMETHING", tune.speech_time);
        }
        return;
    }
    if (in->mouse_pressed[INPUT_MOUSE_LEFT] && !tilemap_solid_at(&w->room, p->cursor)) {
        p->goal = p->cursor;
        p->has_goal = true;
        flow_build(&w->to_goal, &w->room, p->goal);   /* the way there from everywhere, round the walls */
    }
}

/* The push that takes the hero one tick nearer his goal: along the flow
 * field cell by cell, then straight to the very spot once he is in its
 * cell. 'reach' is how far he moves in a tick: nearer than that, he is
 * there. Returns (0, 0), and forgets the goal, when he has arrived or
 * there is no way. */
static Vec2 goal_push(World *w, float reach)
{
    Player *p = &w->player;
    const int steps = flow_steps(&w->to_goal, &w->room, p->pos);
    if (steps == FLOW_UNREACHABLE) {
        p->has_goal = false;
        return vec2(0.0f, 0.0f);
    }
    if (steps > 0) return flow_direction(&w->to_goal, &w->room, p->pos);
    const Vec2 to = vec2_sub(p->goal, p->pos);
    const float far = vec2_length(to);
    if (far <= reach + 1.0f) {
        p->has_goal = false;
        return vec2(0.0f, 0.0f);
    }
    return vec2_scale(to, 1.0f / far);
}

/* The thing in the cell the hero stands on, used: a chest opens (points), a
 * key is picked up and carried, the locked chest opens if he carries the
 * key (which is used up) and otherwise he says so. A thing taken leaves
 * plain floor. (This is how a game changes its map: tilemap_set.) */
static void open_chest(World *w)
{
    int col = 0, row = 0;
    if (!tilemap_cell_at(&w->room, w->player.pos, &col, &row)) return;
    const bool stepped_on = col != w->thing_col || row != w->thing_row;   /* this tick he came onto the cell */
    w->thing_col = col;
    w->thing_row = row;
    const char what = tilemap_get(&w->room, col, row);
    const Vec2 at = tilemap_cell_center(&w->room, col, row);
    int points = 0;
    if (what == 'C') {
        points = tune.score_chest;
        emit(w, EVT_CHEST_OPENED, 0, at.x);
    } else if (what == 'K') {
        if (!inventory_add(&w->carried, ITEM_KEY)) return;                 /* (hands full: it stays where it is) */
        emit(w, EVT_KEY_TAKEN, 0, at.x);
        speech_say(&w->said, "A KEY", tune.speech_time);
    } else if (what == 'G') {
        if (!inventory_remove(&w->carried, ITEM_KEY)) {
            if (stepped_on) speech_say(&w->said, "LOCKED. FIND THE KEY", tune.speech_time);
            return;
        }
        points = tune.score_gold_chest;
        emit(w, EVT_CHEST_OPENED, 1, at.x);                                /* value 1: the locked one */
        speech_say(&w->said, "THE KEY FITS", tune.speech_time);
    } else {
        return;
    }
    tilemap_set(&w->room, col, row, '.');
    particles_sparks(&w->particles, at, (Color){ 1.0f, 0.85f, 0.3f, 1.0f }, 12, 0.0f);
    if (points > 0) add_score(w, points, at.x);
}

/* The way to the hero from every cell, for the crawlers: built again only
 * when he has moved into another cell (or the map is new). */
static void update_flow(World *w)
{
    int col = 0, row = 0;
    if (!tilemap_cell_at(&w->room, w->player.pos, &col, &row)) return;
    if (w->to_hero.valid && col == w->hero_col && row == w->hero_row) return;
    flow_build(&w->to_hero, &w->room, w->player.pos);
    w->hero_col = col;
    w->hero_row = row;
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

    /* The push from the keys or the stick. Diagonals aren't faster: a
     * (1, 1) push is scaled back to length 1. */
    Vec2 push = vec2(in->move_x, in->move_y);
    float len = vec2_length(push);
    if (len > 1.0f) {
        push = vec2_scale(push, 1.0f / len);
        len = 1.0f;
    }
    const float speed = tune.player_speed * ship_def(w->ship)->speed;
    use_mouse(w, in);
    if (len > 0.1f) {
        p->has_goal = false;                       /* the keys take over from a click */
    } else if (p->has_goal) {
        push = goal_push(w, speed * dt);           /* walking to where the click was */
        len = vec2_length(push);
    }
    /* He faces the mouse while it is in use; otherwise the way he moves;
     * standing still he keeps facing where he did. */
    if (p->mouse_aim) {
        const Vec2 to = vec2_sub(p->cursor, p->pos);
        const float far = vec2_length(to);
        if (far > 1.0f) p->aim = vec2_scale(to, 1.0f / far);
    } else if (len > 0.1f) {
        p->aim = vec2_scale(push, 1.0f / len);
    }
    p->pos = tilemap_move(&w->room, p->pos, player_half(w), vec2_scale(push, speed * dt));   /* the walls stop him; he slides along them */
    open_chest(w);

    if (try_fire(w, in)) {
        particles_sparks(&w->particles, hero_muzzle(p->pos, player_half(w) * 2.0f, p->aim), SHOT_SPARK, 4, 0.0f);
        emit(w, EVT_SHOT_FIRED, 0, p->pos.x);
    }
}

/* The index of a crawler the path a-b passes through, or -1. */
static int enemy_on_path(const World *w, Vec2 a, Vec2 b)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (w->enemies[i].active && segment_point_distance(a, b, w->enemies[i].pos) <= tune.enemy_hit_radius) return i;
    }
    return -1;
}

static void destroy_enemy(World *w, Enemy *e, bool by_shot)
{
    e->active = false;
    particles_explosion(&w->particles, e->pos, ENEMY_SPARK);
    shake_add(&w->shake, tune.trauma_enemy, 1.0f);
    if (!by_shot) return;
    if (run_combo_hit(&w->combo, tune.combo_window, tune.combo_max)) emit(w, EVT_COMBO_CHANGED, w->combo.level, e->pos.x);
    emit(w, EVT_ENEMY_SHOT, w->combo.level, e->pos.x);
    add_score(w, tune.score_enemy * w->combo.level, e->pos.x);
}

static void update_shots(World *w, float dt)
{
    const float speed = tune.shot_speed * ship_def(w->ship)->shot_speed;
    for (int i = 0; i < SHOT_MAX; i++) {
        Shot *s = &w->shots[i];
        if (!s->active) continue;
        s->prev_pos = s->pos;
        s->pos = vec2_add(s->pos, vec2_scale(s->dir, speed * dt));
        int hit = enemy_on_path(w, s->prev_pos, s->pos);
        if (hit >= 0) {
            s->active = false;
            destroy_enemy(w, &w->enemies[hit], true);
        } else if (tilemap_path_blocked(&w->room, s->prev_pos, s->pos)) {   /* a wall: it stops there, a miss */
            s->active = false;
            particles_sparks(&w->particles, s->prev_pos, SHOT_SPARK, 3, 0.0f);
            w->wave_misses++;
            emit(w, EVT_SHOT_MISSED, 0, s->pos.x);
        }
    }
}

static void kill_player(World *w)
{
    Player *p = &w->player;
    p->alive = false;
    p->dead_time = 0.0f;
    w->wave_life_lost = true;
    combo_break(w);
    if (!w->cheat_infinite_lives) w->lives--;
    particles_player_explosion(&w->particles, p->pos);
    shake_add(&w->shake, tune.trauma_death, 1.0f);
    emit(w, EVT_PLAYER_HIT, 0, p->pos.x);
}

/* A crawler that can walk straight to the hero (its whole body, not just
 * its middle, clear of the walls all the way) goes straight for him, as
 * does one in his own cell. One that can't follows the flow field: cell
 * by cell along the shortest way round the walls, lining its body up with
 * a corridor before it goes in (flow_direction_body), so it does not catch
 * a corner. If something still stops it, it wanders off another way for a
 * moment. */
static void update_enemy(World *w, Enemy *e, float dt)
{
    const float speed = tune.enemy_speed * (1.0f + tune.enemy_speed_gain * wave_pressure(w->wave, w->difficulty));
    const float half = tune.enemy_size * 0.5f;   /* the crawler is a square this far from its middle to each side */
    e->prev_pos = e->pos;
    Vec2 way = e->wander;
    if (e->wander_time > 0.0f) {
        e->wander_time -= dt;
    } else {
        const Vec2 to = vec2_sub(w->player.pos, e->pos);
        const float dist = vec2_length(to);
        const bool sees = flow_steps(&w->to_hero, &w->room, e->pos) == 0 || !tilemap_box_path_blocked(&w->room, e->pos, w->player.pos, half);
        way = !sees ? flow_direction_body(&w->to_hero, &w->room, e->pos, half) : dist > 1.0f ? vec2_scale(to, 1.0f / dist) : vec2(0.0f, 0.0f);
    }
    e->pos = tilemap_move(&w->room, e->pos, half, vec2_scale(way, speed * dt));
    /* Covered less than half the ground it meant to: a wall. Pick a new way. */
    if (speed > 0.0f && vec2_length(way) > 0.5f && vec2_length(vec2_sub(e->pos, e->prev_pos)) < speed * dt * 0.5f) {
        const float a = rng_float_range(&w->rng, 0.0f, 2.0f * SDL_PI_F);
        e->wander = vec2(SDL_cosf(a), SDL_sinf(a));
        e->wander_time = tune.enemy_wander_time;
    }
}

static void update_enemies(World *w, float dt)
{
    const Player *p = &w->player;
    const float reach = tune.player_hit_radius * ship_def(w->ship)->hit_radius;
    for (int i = 0; i < ENEMY_MAX; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        update_enemy(w, e, dt);
        if (p->alive && p->invuln <= 0.0f && !w->cheat_immortal && vec2_length(vec2_sub(e->pos, p->pos)) <= reach) {
            destroy_enemy(w, e, false);
            kill_player(w);
        }
    }
}

/* After the explosion: the hero back on his mark, or game over on the last life. */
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
    update_player(w, in, dt);
    update_shots(w, dt);
    update_enemies(w, dt);
    update_dead_player(w);
    if (w->phase != PHASE_PLAYING) return;   /* game over */

    if (w->player.alive && world_enemies_alive(w) == 0) {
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
    speech_update(&w->said, dt);
    if (w->phase != PHASE_GAME_OVER && w->player.alive) aim_camera(w, tune.camera_rate, dt);
    else w->camera.prev_pos = w->camera.pos;   /* standing still: nothing to glide between */
    update_flow(w);

    switch (w->phase) {
    case PHASE_WAVE_INTRO:
        update_player(w, in, dt);   /* walk and fire while "GET READY" shows; the crawlers wait */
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
    /* Calm between rooms; full on the last life; in between, rising with the room. */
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
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (w->enemies[i].active) destroy_enemy(w, &w->enemies[i], false);
    }
}

int world_cheat_skip_wave(World *w)
{
    if (w->phase == PHASE_GAME_OVER) return w->wave;
    w->cheated = true;
    start_wave(w, w->wave + 1);
    return w->wave;   /* the wave it is at now (app_skip_to_wave) */
}
