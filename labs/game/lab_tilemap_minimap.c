/* =============================================================================
 * game/lab_tilemap_minimap.c: the TILE MAP MINIMAP lab (see lab_tilemap_minimap.h)
 *
 * start / update are the rules (pure: the LabTick only); draw puts the
 * world under a camera, then the minimap over it in screen units; the bot
 * finds its way with a flow field (physics/flow.h) built afresh at each
 * call, so it depends on nothing but the state and the tick.
 * ============================================================================= */

#include "game/lab_tilemap_minimap.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "physics/flow.h"
#include "render/font.h"
#include "render/neon.h"
#include "ui/tilemap_minimap.h"

/* The lab's numbers: world units, screen units, seconds. */
static const float CELL         = 60.0f;    /* a cell's side, world units */
static const float HALF         = 15.0f;    /* the walker's half size */
static const float SPEED        = 330.0f;   /* his speed, units a second (under a cell a tick) */
static const float WANDER_SPEED = 140.0f;
static const float WANDER_HALF  = 12.0f;
static const float WANDER_TURN  = 0.008f;   /* the chance a tick that a wanderer turns by itself */
static const float SIGHT        = 6.0f;     /* how far he sees, cells */
static const float CAMERA_RATE  = 6.0f;
static const float ZOOM_START   = 0.32f;    /* the centred map's scale at the start */
static const float ZOOM_MIN     = 0.12f;
static const float ZOOM_MAX     = 0.8f;
static const float ZOOM_STEP    = 0.12f;    /* a wheel notch's share */
static const float ZOOM_RATE    = 1.2f;     /* the arrows' zoom, share a second */
static const float MAP_RIGHT    = 1880.0f;  /* the minimap's rectangle: top right, under the header strip */
static const float MAP_TOP      = 120.0f;
static const float MAP_W        = 512.0f;
static const float MAP_H        = 288.0f;
static const float HELP_Y       = 1030.0f;
static const float HELP_SIZE    = 22.0f;
static const int   BOT_SWITCH   = 360;      /* the bot switches the map every this many ticks */

/* Colours: art direction, so they stay in code. */
static const Color WALL_LINE  = { 0.3f, 0.55f, 1.0f, 1.0f };
static const Color WALL_FILL  = { 0.02f, 0.04f, 0.12f, 1.0f };
static const Color SELF       = { 0.3f, 0.95f, 1.0f, 1.0f };
static const Color WANDERER   = { 1.0f, 0.35f, 0.75f, 1.0f };
static const Color GOAL       = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color MAP_BACK   = { 0.0f, 0.02f, 0.06f, 0.95f };
static const Color MAP_FLOOR  = { 0.15f, 0.3f, 0.6f, 0.35f };
static const Color MAP_ROOM   = { 0.3f, 0.75f, 1.0f, 0.3f };
static const Color MAP_WALL   = { 0.45f, 0.65f, 1.0f, 0.95f };
static const Color MAP_DIM    = { 0.25f, 0.35f, 0.6f, 0.25f };
static const Color MAP_VIEW   = { 0.6f, 0.8f, 1.0f, 0.5f };
static const Color MAP_FRAME  = { 0.3f, 0.55f, 1.0f, 0.9f };
static const Color HELP       = { 0.55f, 0.7f, 0.85f, 1.0f };

/* The four ways a wanderer can walk. */
static const Vec2 AXES[4] = { { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f } };

/* ---- The rules ---------------------------------------------------------------- */

/* Marks what he sees from where he stands: every open cell within SIGHT
 * whose middle he has a clear line to, and the walls round each. */
static void reveal(LabTilemapMinimap *s)
{
    int pc = 0, pr = 0;
    if (!tilemap_cell_at(&s->map, s->pos, &pc, &pr)) return;
    const int reach = (int)SIGHT;
    for (int row = pr - reach; row <= pr + reach; row++) {
        for (int col = pc - reach; col <= pc + reach; col++) {
            if (col < 0 || row < 0 || col >= s->map.cols || row >= s->map.rows) continue;
            if (s->known[row][col] || tilemap_get(&s->map, col, row) == '#') continue;
            const float dc = (float)(col - pc), dr = (float)(row - pr);
            if (dc * dc + dr * dr > SIGHT * SIGHT) continue;
            if (tilemap_path_blocked(&s->map, s->pos, tilemap_cell_center(&s->map, col, row))) continue;
            s->known[row][col] = 1;
            s->known_floor++;
            /* The walls beside a cell in sight are seen too. */
            for (int r = row - 1; r <= row + 1; r++) {
                for (int c = col - 1; c <= col + 1; c++) {
                    if (c >= 0 && r >= 0 && c < s->map.cols && r < s->map.rows && tilemap_get(&s->map, c, r) == '#') s->known[r][c] = 1;
                }
            }
        }
    }
}

void lab_tilemap_minimap_start(LabTilemapMinimap *s, Uint64 seed)
{
    MapRules rules = map_rules_default();
    rules.seed = seed;
    rules.cols = LAB_TMM_COLS;
    rules.rows = LAB_TMM_ROWS;
    rules.rooms = 9;
    rules.room_min = 4;
    rules.room_max = 9;
    rules.corridor = 1;
    s->room_count = map_generate(&s->map, &rules, CELL, vec2(0.0f, 0.0f), s->rooms);
    for (int row = 0; row < s->map.rows; row++) {
        for (int col = 0; col < s->map.cols; col++) s->floor_count += tilemap_get(&s->map, col, row) != '#';
    }
    s->pos = s->prev_pos = map_room_center(&s->map, &s->rooms[0]);
    s->zoom = ZOOM_START;
    s->centred = 1;
    camera_init(&s->camera, s->pos);
    camera_clamp(&s->camera, vec2(0.0f, 0.0f), vec2((float)s->map.cols * CELL, (float)s->map.rows * CELL));
    s->camera.prev_pos = s->camera.pos;
    for (int i = 0; i < LAB_TMM_WANDERERS; i++) {
        LabTmmWanderer *w = &s->wanderers[i];
        w->pos = w->prev_pos = map_room_center(&s->map, &s->rooms[(i + 1) % s->room_count]);
        w->dir = AXES[i % 4];
    }
    reveal(s);
}

/* One wanderer's tick: on along its way; a new way when a wall stops it, or now and then. */
static void wander(LabTilemapMinimap *s, LabTmmWanderer *w, const LabTick *t)
{
    w->prev_pos = w->pos;
    const float step = WANDER_SPEED * t->dt;
    w->pos = tilemap_move(&s->map, w->pos, WANDER_HALF, vec2_scale(w->dir, step));
    const bool stopped = vec2_length(vec2_sub(w->pos, w->prev_pos)) < step * 0.5f;
    if (stopped || rng_float01(t->rng) < WANDER_TURN) w->dir = AXES[rng_range(t->rng, 0, 4)];
}

void lab_tilemap_minimap_update(LabTilemapMinimap *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_pos = s->pos;
    s->camera.prev_pos = s->camera.pos;

    Vec2 push = vec2(in->move_x, in->move_y);
    const float len = vec2_length(push);
    if (len > 1.0f) push = vec2_scale(push, 1.0f / len);   /* a diagonal is no faster */
    s->pos = tilemap_move(&s->map, s->pos, HALF, vec2_scale(push, SPEED * t->dt));
    if (len > 0.1f) s->heading = SDL_atan2f(push.y, push.x);

    if (input_pressed(in, ACTION_FIRE)) {
        s->centred = !s->centred;
        s->switches++;
        lab_emit(t, EVT_LAB_PING, s->centred, MAP_RIGHT);
    }
    /* Zoom: a wheel notch (or two fingers on a trackpad) a step; the arrows smoothly. */
    s->zoom *= 1.0f + in->wheel * ZOOM_STEP - in->axis[AXIS_LOOK_Y] * ZOOM_RATE * t->dt;
    s->zoom = SDL_clamp(s->zoom, ZOOM_MIN, ZOOM_MAX);

    reveal(s);
    for (int i = 0; i < LAB_TMM_WANDERERS; i++) wander(s, &s->wanderers[i], t);
    camera_follow(&s->camera, s->pos, CAMERA_RATE, t->dt);
    camera_clamp(&s->camera, vec2(0.0f, 0.0f), vec2((float)s->map.cols * CELL, (float)s->map.rows * CELL));
}

/* ---- Drawing ------------------------------------------------------------------ */

/* The minimap's queries: 'ctx' is the lab's state, or one room. */
static bool known_cell(const void *ctx, int col, int row)
{
    const LabTilemapMinimap *s = ctx;   /* a void pointer converts to any object pointer in C */
    return col >= 0 && row >= 0 && col < LAB_TMM_COLS && row < LAB_TMM_ROWS && s->known[row][col] != 0;
}

static bool known_floor(const void *ctx, int col, int row)
{
    const LabTilemapMinimap *s = ctx;
    return known_cell(ctx, col, row) && tilemap_get(&s->map, col, row) != '#';
}

static bool in_room(const void *ctx, int col, int row)
{
    const MapRoom *m = ctx;
    return col >= m->col && col < m->col + m->cols && row >= m->row && row < m->row + m->rows;
}

/* The room he stands in, or NULL in a corridor. */
static const MapRoom *room_at(const LabTilemapMinimap *s, Vec2 p)
{
    int col = 0, row = 0;
    if (!tilemap_cell_at(&s->map, p, &col, &row)) return NULL;
    for (int i = 0; i < s->room_count; i++) {
        if (in_room(&s->rooms[i], col, row)) return &s->rooms[i];
    }
    return NULL;
}

/* The world, in world units under the camera. */
static void draw_world(const LabTilemapMinimap *s, Renderer *r, float alpha, float time)
{
    camera_begin(&s->camera, r, alpha, vec2(0.0f, 0.0f));
    Vec2 view_min, view_max;
    camera_view(&s->camera, &view_min, &view_max);
    tilemap_draw_view(&s->map, r, WALL_LINE, WALL_FILL, 3.0f, vec2_sub(view_min, vec2(CELL, CELL)), vec2_add(view_max, vec2(CELL, CELL)));
    const Vec2 goal = map_room_center(&s->map, &s->rooms[s->room_count - 1]);
    neon_ngon(r, goal, 26.0f + 4.0f * SDL_sinf(time * 4.0f), 4, 0.0f, 3.0f, GOAL);
    for (int i = 0; i < LAB_TMM_WANDERERS; i++) {
        const LabTmmWanderer *w = &s->wanderers[i];
        neon_ngon(r, vec2_lerp(w->prev_pos, w->pos, alpha), WANDER_HALF * 1.4f, 4, SDL_PI_F * 0.25f, 3.0f, WANDERER);
    }
    const Vec2 self = vec2_lerp(s->prev_pos, s->pos, alpha);
    neon_ngon(r, self, HALF * 1.5f, 3, s->heading, 3.0f, SELF);
    camera_end(r);
}

/* The minimap in the top right corner. */
static void draw_map(const LabTilemapMinimap *s, Renderer *r, float alpha)
{
    const Vec2 lo = vec2(MAP_RIGHT - MAP_W, MAP_TOP), hi = vec2(MAP_RIGHT, MAP_TOP + MAP_H);
    const Vec2 self = vec2_lerp(s->prev_pos, s->pos, alpha);
    const TilemapMinimap v = s->centred ? tilemap_minimap_follow(lo, hi, s->zoom, self) : tilemap_minimap_fit(&s->map, lo, hi);
    tilemap_minimap_back(&v, r, MAP_BACK);
    tilemap_minimap_cells(&s->map, r, &v, known_floor, s, MAP_FLOOR);
    const MapRoom *room = room_at(s, s->pos);
    if (room != NULL) tilemap_minimap_cells(&s->map, r, &v, in_room, room, MAP_ROOM);
    const TilemapMinimapStyle walls = { .wall = MAP_WALL, .wall_unknown = MAP_DIM, .width = 2.0f,
                                        .known = known_cell, .known_ctx = s };
    tilemap_draw_minimap(&s->map, r, &v, &walls);
    Vec2 view_min, view_max;
    camera_view(&s->camera, &view_min, &view_max);
    tilemap_minimap_view(&v, r, view_min, view_max, 1.0f, MAP_VIEW);

    TilemapBlip blips[LAB_TMM_WANDERERS + 1];   /* a local array: the map only reads it during the call */
    int count = 0;
    for (int i = 0; i < LAB_TMM_WANDERERS; i++) {
        const LabTmmWanderer *w = &s->wanderers[i];
        blips[count++] = (TilemapBlip){ .pos = vec2_lerp(w->prev_pos, w->pos, alpha), .color = WANDERER, .size = 6.0f,
                                        .shape = TILEMAP_BLIP_SQUARE };
    }
    blips[count++] = (TilemapBlip){ .pos = map_room_center(&s->map, &s->rooms[s->room_count - 1]), .color = GOAL,
                                    .size = 14.0f, .shape = TILEMAP_BLIP_DIAMOND, .edge = true };
    tilemap_minimap_blips(&v, r, blips, count);
    tilemap_minimap_heading(&v, r, self, s->heading, 16.0f, SELF);
    tilemap_minimap_frame(&v, r, 1.5f, MAP_FRAME);
}

void lab_tilemap_minimap_draw(const LabTilemapMinimap *s, Renderer *r, float alpha, float time)
{
    draw_world(s, r, alpha, time);
    draw_map(s, r, alpha);
    char text[128];   /* snprintf never writes past 'sizeof text' bytes */
    const int share = s->floor_count > 0 ? s->known_floor * 100 / s->floor_count : 0;
    snprintf(text, sizeof text, "WASD: WALK   FIRE: %s   WHEEL OR UP/DOWN: ZOOM   EXPLORED %d%%",
             s->centred ? "WHOLE MAP" : "CENTRED", share);
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
}

/* ---- The bot ------------------------------------------------------------------ */

void lab_tilemap_minimap_bot(const LabTilemapMinimap *s, Input *in, Uint64 tick)
{
    /* 18 KB: too big for the stack, so static; rebuilt at every call, so
     * nothing carries over from one call to the next. */
    static FlowField way;
    if (s->room_count <= 0) return;
    int target = -1;
    for (int i = 0; i < s->room_count && target < 0; i++) {
        int col = 0, row = 0;
        const Vec2 c = map_room_center(&s->map, &s->rooms[i]);
        if (tilemap_cell_at(&s->map, c, &col, &row) && !s->known[row][col]) target = i;
    }
    if (target < 0) target = (int)((tick / 600u) % (Uint64)s->room_count);   /* all seen: round them again */
    const Vec2 goal = map_room_center(&s->map, &s->rooms[target]);
    Vec2 dir;
    if (!tilemap_box_path_blocked(&s->map, s->pos, goal, HALF)) {
        const Vec2 d = vec2_sub(goal, s->pos);
        const float len = vec2_length(d);
        dir = len > 1.0f ? vec2_scale(d, 1.0f / len) : vec2(0.0f, 0.0f);
    } else {
        flow_build(&way, &s->map, goal);
        dir = flow_direction_body(&way, &s->map, s->pos, HALF);
    }
    in->axis[AXIS_MOVE_X] = dir.x;
    in->axis[AXIS_MOVE_Y] = dir.y;
    const Uint64 phase = tick % (Uint64)BOT_SWITCH, half = (Uint64)BOT_SWITCH / 2u;
    in->down[ACTION_FIRE] = phase >= half && phase < half + 2u;   /* a two-tick tap halfway through each round */
}
