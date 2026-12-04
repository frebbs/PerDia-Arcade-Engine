# Cookbook: a 2D game

Part of the guide to making a game on PerDia Arcade Engine: [the contents](../MAKING_A_GAME.md). A **2D** game is flat: a fixed
shooter's field, a side view with gravity, or a top-down map. Everything is drawn through the renderer's 2D batch in the
screen's 1920 x 1080 units, with neon lines, glows and fills, and a `Camera` when the world is bigger than the screen. A
new 2D game begins from the blank starter [`starter/`](../../starter/) (made by `tools/new_game.py`); the examples to read are
`sample/` (a fixed shooter: the whole contract in its smallest form), `arena/` (a side view with gravity, generated
land, blocks, parallax) and `rooms/` (top-down rooms, generated maps, flow fields, point and click). Every snippet below
is copied from them (or from an engine header, where no example uses the piece) and checked by `tools/check_docs.py`.
The details are in [2D recipes](06-2d-recipes.md). The other cookbooks: [3D projected](cookbook-projected.md), [every kind](cookbook-shared.md).

## I want ... (the table)
| I want | Header | Functions and types | Where a game does it |
|---|---|---|---|
| a pool of enemies or shots | (the game's own `World`) | fixed arrays with `active` flags | `sample/game/world.c` |
| to draw glowing lines and shapes | `render/neon.h`, `render/renderer.h` | `neon_line`, `neon_poly`, `renderer_glow`, `renderer_rect` | `sample/game/world_draw.c` |
| a picture with a vector fallback | `render/art.h`, `render/renderer.h` | `art_get`, `renderer_sprite` | `sample/game/world_draw.c` |
| a picture made of parts | `render/shape.h` | `ShapePart`, `Shape`, `shape_draw`, `SHAPE_LINE`, `SHAPE_BOX`, `SHAPE_FILL`, `SHAPE_RING` | `arena/game/world_draw.c`, `rooms/game/world_draw.c` |
| sparks, explosions, debris | `render/particle.h` | `particles_init`, `particles_explosion`, `particles_sparks`, `particles_update`, `particles_draw` | `sample/game/world.c`, `arena/game/world.c` |
| screen shake | `render/shake.h` | `Shake`, `shake_add`, `shake_decay`, `shake_offset`, `renderer_set_offset` | `sample/game/world.c`, `sample/game/world_draw.c` |
| a world bigger than the screen | `render/camera.h` | `Camera`, `camera_init`, `camera_follow`, `camera_clamp`, `camera_begin`, `camera_end`, `camera_view` | `arena/game/world.c`, `rooms/game/world.c` |
| the mouse in world units | `render/camera.h`, `input/input.h` | `camera_to_world`, `camera_to_screen`, `Input.mouse_x` | `rooms/game/world.c` |
| land with gravity, water and bridges | `physics/ground.h` | `Ground`, `GroundBody`, `GroundBodyMove`, `ground_body_move_default`, `ground_init`, `ground_body_step`, `ground_y_at`, `ground_kind_at`, `ground_draw_styled`, `ground_style_default` | `arena/game/world.c` |
| land generated as the game moves | `physics/landgen.h` | `LandRules`, `land_rules_default`, `land_fill`, `land_follow`, `land_chunk_feature` | `arena/game/world.c` |
| crates and platforms | `physics/blocks.h` | `Blocks`, `blocks_add`, `blocks_collide`, `blocks_on_path`, `blocks_remove` | `arena/game/world_objects.c` |
| what the player changed to stay changed | `systems/worldchanges.h` | `WorldChanges`, `worldchanges_init`, `worldchanges_set`, `worldchanges_get`, `worldchanges_of_chunk`, `WORLDCHANGES_FORGET_FARTHEST` | `arena/game/world_objects.c` |
| far hills that slide slower | `render/parallax.h` | `ParallaxRidge`, `parallax_ridge_default`, `parallax_ridge_draw`, `parallax_hash01` | `arena/game/scenery.c` |
| a room from rows of text | `physics/tilemap.h` | `Tilemap`, `tilemap_from_text`, `tilemap_get`, `tilemap_set`, `tilemap_move`, `tilemap_draw_view` | `rooms/game/world.c`, `rooms/game/world_draw.c` |
| line of sight through walls; room for a body to walk straight | `physics/tilemap.h` | `tilemap_path_blocked`, `tilemap_box_path_blocked` | `rooms/game/world.c` |
| a map of rooms and corridors | `physics/mapgen.h` | `MapRules`, `map_rules_default`, `map_generate`, `MapRoom`, `map_room_center` | `rooms/game/world.c` |
| enemies that find the way | `physics/flow.h` | `FlowField`, `flow_build`, `flow_direction`, `flow_direction_body`, `flow_steps`, `FLOW_UNREACHABLE` | `rooms/game/world.c` |
| did a fast shot hit? | `core/math.h` | `segment_point_distance` | `rooms/game/world.c`, `arena/game/world_enemies.c` |
| a pool of 2D shots drawn as streaks | `physics/shots2d.h` | `Shots2D`, `shot2d_look_default`, `shots2d_spawn`, `shots2d_update`, `shots2d_draw` | the header |
| walls chipped by shots | `physics/cellwall.h` | `CellWall`, `cellwall_begin`, `cellwall_add`, `cellwall_hit_box` | the header |
| something that spreads cell to cell | `physics/spread.h` | `Spread`, `spread_init`, `spread_step`, `spread_clear_area` | `orbit/game/arms.c` |
| stars streaming past | `render/starfield.h` | `StarfieldStyle`, `starfield_style_default`, `starfield_draw_stars` | the header |
| things carried, and a click on them | `ui/inventory.h` | `Inventory`, `InventoryBar`, `inventory_bar_default`, `inventory_add`, `inventory_slot_at`, `inventory_draw_slots` | `rooms/game/world.c` |
| a line of words over a character | `ui/speech.h` | `speech_say`, `speech_update`, `speech_draw`, `label_draw` | `rooms/game/world.c`, `rooms/game/world_draw.c` |
| the HUD on the screen's corners | `ui/hud.h` | `hud_text`, `HudAnchor`, `hud_size`, `hud_bar`, `hud_bar_style_default` | `arena/game/world_draw.c` |
| a demo bot | `input/input.h` | `Input.down`, `Input.pressed`, `Input.move_x` | `sample/game/demo_bot.c` |

## Pools with active flags
No allocation in the game loop: each kind of thing is a fixed array in the World, and a slot is used when its `active`
flag is set. Firing finds the first free slot; a shot that hits or leaves clears its flag. `prev_pos` keeps the last
tick's place for drawing between ticks.
<!-- from: sample/game/world.c -->
```c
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
```

<!-- from: sample/game/world.c -->
```c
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
```

## Drawing with neon lines, and a picture when there is one
`neon_poly` draws a closed outline (it joins the last point to the first) and `renderer_glow` a soft halo. A thing whose
picture is listed in `game/art.def` is drawn from it once the file exists (`art_get` returns NULL until then), so the
vector shape is always the fallback. `vec2_lerp` blends the last two ticks.
<!-- from: sample/game/world_draw.c -->
```c
static void draw_pods(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Texture *tex = art_get(art, ART_POD);
    const float half = tune.pod_size * 0.5f;
    /* The vector pod: a diamond. Points around (0, 0); neon_poly joins the last to the first. */
    const Vec2 shape[4] = { { 0, -half }, { half * 0.8f, 0 }, { 0, half }, { -half * 0.8f, 0 } };
    for (int i = 0; i < POD_MAX; i++) {
        const Pod *pod = &w->pods[i];
        if (!pod->active) continue;
        Vec2 pos = vec2_lerp(pod->prev_pos, pod->pos, alpha);
        if (tex != NULL) {
            renderer_sprite(r, tex, pos, tune.pod_size, tune.pod_size, 0.0f, (Color){ 1.0f, 1.0f, 1.0f, 1.0f });
            continue;
        }
        float pulse = 0.85f + 0.15f * SDL_sinf(w->time * 5.0f + pod->sway_phase);
        renderer_glow(r, pos, half * 0.9f, color_with_alpha(POD_COLOR, 0.35f * pulse));
        neon_poly(r, shape, 4, pos, tune.vector_line_width, color_scale(POD_COLOR, pulse));
    }
}
```

## A picture made of parts
`render/shape.h` draws a table of `ShapePart`s (lines, boxes, fills, rings) at a place and a scale. The table is
`static const`, read-only data; the `Shape` only points at it, and `sizeof TABLE / sizeof TABLE[0]` counts its parts.
<!-- from: rooms/game/world_draw.c -->
```c
/* A chest, from basic parts (render/shape.h): a box with a lid line and a
 * lock, in units of a third of a cell, its origin at the cell's middle. */
static const ShapePart CHEST_PARTS[] = {
    { SHAPE_FILL, -1.0f, -0.7f, 1.0f,  0.8f, { 0.10f, 0.07f, 0.02f, 0.9f } },
    { SHAPE_BOX,  -1.0f, -0.7f, 1.0f,  0.8f, { 1.0f, 0.85f, 0.3f, 1.0f } },
    { SHAPE_LINE, -1.0f, -0.1f, 1.0f, -0.1f, { 1.0f, 0.85f, 0.3f, 1.0f } },
    { SHAPE_RING,  0.0f,  0.2f, 0.2f,  0.0f, { 1.0f, 0.95f, 0.6f, 1.0f } },
};
static const Shape CHEST_SHAPE = { CHEST_PARTS, (int)(sizeof CHEST_PARTS / sizeof CHEST_PARTS[0]) };
```

<!-- from: arena/game/world_draw.c -->
```c
        if (k->kind == OBJECT_CRATE) {
            /* The shape stands on its origin: the middle of the block's bottom edge. One unit = half the crate. */
            shape_draw(r, &CRATE_SHAPE, vec2(k->pos.x, k->pos.y + k->half.y), k->half.x, 1.0f, tune.vector_line_width * 0.8f);
```

## Effects and screen shake
The particle pool has its own random generator, seeded from the game's seed, so effects never change the rules. A knock
adds "trauma" to a `Shake`; each tick decays it; the drawing offsets the view by `shake_offset` (through
`camera_begin`, or `renderer_set_offset` without a camera).
<!-- from: sample/game/world.c -->
```c
static void destroy_pod(World *w, Pod *pod)
{
    pod->active = false;
    particles_explosion(&w->particles, pod->pos, POD_SPARK);
    shake_add(&w->shake, tune.trauma_pod, 1.0f);
}
```

<!-- from: sample/game/world_draw.c -->
```c
    renderer_set_offset(r, shake_offset(&w->shake, tune.shake_max, w->shake_strength, w->time));
```

## A camera that follows
A `Camera` (`render/camera.h`) eases after a point each tick (`camera_follow`) and can be kept inside the map
(`camera_clamp`). Everything between `camera_begin` and `camera_end` is drawn in world units; the HUD after it stays on
the screen. `camera_view` gives the corners of what is in view, to draw only that.
<!-- from: rooms/game/world.c -->
```c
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
```

<!-- from: rooms/game/world_draw.c -->
```c
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    backdrop_draw(r, art, ui_tick, alpha, tune.backdrop_field_strength, NULL);

    /* THE MAP, through the camera (on a hand-made room the camera stays put
     * and this is the whole room). Only what is in view is drawn. */
    camera_begin(&w->camera, r, alpha, shake_offset(&w->shake, tune.shake_max, w->shake_strength, w->time));   /* shake: render/shake.h */
    Vec2 view_min, view_max;
    camera_view(&w->camera, &view_min, &view_max);
    tilemap_draw_view(&w->room, r, WALL_LINE, WALL_FILL, tune.vector_line_width * 0.8f, view_min, view_max);
    draw_chests(w, r, view_min, view_max);
    draw_enemies(w, r, art, alpha);
    draw_player(w, r, alpha);
    draw_pointer(w, r);
    particles_draw(&w->particles, r, alpha, art_dot(art));
    camera_end(r);   /* THE HUD, in screen coordinates: it never scrolls or shakes */
```

## The mouse, and a click to walk
`camera_to_world` turns the pointer's screen place into the world's. A click on floor sets a goal and builds a flow field
to it (`physics/flow.h`): the way there from every cell, round the walls.
<!-- from: rooms/game/world.c -->
```c
    p->cursor = camera_to_world(&w->camera, vec2(in->mouse_x, in->mouse_y));
    ...
    if (in->mouse_pressed[INPUT_MOUSE_LEFT] && !tilemap_solid_at(&w->room, p->cursor)) {
        p->goal = p->cursor;
        p->has_goal = true;
        flow_build(&w->to_goal, &w->room, p->goal);   /* the way there from everywhere, round the walls */
    }
```

## Enemies that find the way
A flow field to the hero is built again only when he moves into another cell. A crawler whose whole body can walk
straight to him (`tilemap_box_path_blocked`), or that is in his cell, goes straight at him; one that cannot follows the
field as a body, lining up with a corridor before it goes in (`flow_direction_body`), so it never catches a corner.
`tilemap_move` slides a box along walls.
<!-- from: rooms/game/world.c -->
```c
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
```

<!-- from: rooms/game/world.c -->
```c
        const Vec2 to = vec2_sub(w->player.pos, e->pos);
        const float dist = vec2_length(to);
        const bool sees = flow_steps(&w->to_hero, &w->room, e->pos) == 0 || !tilemap_box_path_blocked(&w->room, e->pos, w->player.pos, half);
        way = !sees ? flow_direction_body(&w->to_hero, &w->room, e->pos, half) : dist > 1.0f ? vec2_scale(to, 1.0f / dist) : vec2(0.0f, 0.0f);
    }
    e->pos = tilemap_move(&w->room, e->pos, half, vec2_scale(way, speed * dt));
```

## A room from rows of text
A hand-made room is an array of strings: `#` a wall, `.` floor, letters for the game's own things (`P` the player).
`tilemap_from_text` reads it into a `Tilemap`; `tilemap_get` and `tilemap_set` read and change a cell (a chest opened
becomes floor).
<!-- from: rooms/game/world.c -->
```c
        "#.....##................##.....#",
        "#.....##................##.....#",
        "#..............................#",
        "#..............................#",
        "################################",
    },
    {   /* 1: two long walls and a block */
```

<!-- from: rooms/game/world.c -->
```c
    if (!w->generated) {
        tilemap_from_text(&w->room, LAYOUTS[world_room_layout(wave)], ROOM_ROWS, tune.room_cell,
                          vec2(0.0f, (float)GAME_HEIGHT - (float)ROOM_ROWS * tune.room_cell));
        return;
```

Drawing only the walls in view:
<!-- from: rooms/game/world_draw.c -->
```c
    tilemap_draw_view(&w->room, r, WALL_LINE, WALL_FILL, tune.vector_line_width * 0.8f, view_min, view_max);
```

## A generated map of rooms and corridors
`map_generate` (`physics/mapgen.h`) fills a `Tilemap` with rooms joined by corridors from a seed and the tuning file's
sizes (`map_rules_default()` is rooms' own, to change a field of), and lists the rooms; the game then marks its own cells
in them.
<!-- from: rooms/game/world.c -->
```c
    const MapRules rules = {
        .seed = w->seed ^ ((Uint64)wave * 0x9E3779B97F4A7C15ull),
        .cols = tune.map_cols, .rows = tune.map_rows, .rooms = SDL_min(tune.map_rooms_base + wave, MAP_ROOMS_MAX),
        .room_min = tune.map_room_min, .room_max = tune.map_room_max, .corridor = tune.map_corridor,
    };
    w->room_count = map_generate(&w->room, &rules, tune.room_cell, vec2(0.0f, 0.0f), w->rooms);
    int col = 0, row = 0;
    if (tilemap_cell_at(&w->room, map_room_center(&w->room, &w->rooms[0]), &col, &row)) tilemap_set(&w->room, col, row, 'P');
    for (int i = 1; i < w->room_count; i++) tilemap_set(&w->room, w->rooms[i].col + 1, w->rooms[i].row + 1, 'C');   /* a chest near a corner */
```

## Did a fast shot hit?
A shot moves further in a tick than a small enemy is wide, so test the path it covered this tick (`prev_pos` to `pos`),
not only where it ended: `segment_point_distance` (`core/math.h`). `tilemap_path_blocked` tells whether a wall stopped it.
<!-- from: rooms/game/world.c -->
```c
/* The index of a crawler the path a-b passes through, or -1. */
static int enemy_on_path(const World *w, Vec2 a, Vec2 b)
{
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (w->enemies[i].active && segment_point_distance(a, b, w->enemies[i].pos) <= tune.enemy_hit_radius) return i;
    }
    return -1;
}
```

<!-- from: rooms/game/world.c -->
```c
        int hit = enemy_on_path(w, s->prev_pos, s->pos);
        if (hit >= 0) {
            s->active = false;
            destroy_enemy(w, &w->enemies[hit], true);
        } else if (tilemap_path_blocked(&w->room, s->prev_pos, s->pos)) {   /* a wall: it stops there, a miss */
            s->active = false;
            particles_sparks(&w->particles, s->prev_pos, SHOT_SPARK, 3, 0.0f);
```

## Land with gravity
`physics/ground.h` keeps the land as a height map in a window that slides along a long world, with water and bridges. A
thing that walks on it has a `GroundBody`; `ground_body_step` moves it with gravity, slopes and jumps by the numbers in a `GroundBodyMove`
(a compound literal: the fields not named are zero; or `ground_body_move_default()`, arena's hero, with a field changed).
<!-- from: arena/game/world.c -->
```c
GroundBodyMove world_body_move(float feet)
{
    /* A compound literal with named fields: the ones not named are zero. */
    return (GroundBodyMove){
        .gravity = tune.gravity, .max_fall = tune.fall_speed_max, .max_climb = tune.ground_max_climb, .snap = tune.ground_snap,
        .feet = feet, .min_x = tune.player_edge_margin, .max_x = 1.0e9f,   /* the world starts at x = 0 and has no far end */
    };
}
```

<!-- from: arena/game/world.c -->
```c
    const float height = world_player_height(w);
    p->body.vel.x = push.x * tune.player_speed * ship_def(w->ship)->speed;
    if (input_pressed(in, ACTION_JUMP) && p->body.on_ground) p->body.vel.y = -tune.player_jump_speed;
    GroundBodyMove move = world_body_move(height * 0.5f);
    ground_body_step(&p->body, &w->ground, &move, dt);
    blocks_collide(&w->objects, &p->body, height * 0.18f, height * 0.5f, height * 0.5f);   /* crates stop him; he stands on them and on platforms */
```

## Land generated as the game moves
`physics/landgen.h` makes the land chunk by chunk from a seed and a `LandRules` (hills, plateaus, pools, bridges, from
the tuning file; `land_rules_default()` is arena's, to change a field of). `land_follow` slides the window with the
camera and says when new chunks came in.
<!-- from: arena/game/world.c -->
```c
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
```

<!-- from: arena/game/world.c -->
```c
    /* The land's window slides along with the view; when it has moved, the
     * objects of the chunks now in it are put in again. */
    if (land_follow(&w->ground, &w->land, w->camera.pos.x)) world_place_objects(w);
```

Drawn in the game's colours, only what is in view (`ground_style_default()` is these colours, to set the clock and the
view on):
<!-- from: arena/game/world_draw.c -->
```c
    const GroundStyle land = {
        .land_line = LAND_LINE, .land_fill = LAND_FILL, .water_line = WATER_LINE, .water_fill = WATER_FILL, .bridge = BRIDGE_COLOR,
        .line_width = tune.vector_line_width, .bottom = view_max.y + 40.0f,   /* (+40: the fill still covers the bottom when the screen shakes) */
        .time = w->time, .view_min = view_min.x - 100.0f, .view_max = view_max.x + 100.0f,
    };
    scenery_draw_trees(w, r, view_min.x, view_max.x);
    ground_draw_styled(&w->ground, r, &land);
```

## Crates and platforms from blocks
`physics/blocks.h` keeps solid boxes with a kind and a tag of the game's own. `blocks_collide` stops a body and lets it
stand on them; `blocks_on_path` finds the block a shot's path meets.
<!-- from: arena/game/world_objects.c -->
```c
    const LandFeature feature = land_chunk_feature(&w->land, chunk);
    if (feature == LAND_FLAT && roll < tune.crate_chance) {
        if (world_crate_is_broken(w, chunk)) return;
        const float half = tune.crate_size * 0.5f;
        blocks_add(&w->objects, vec2(x, ground_y_at(g, x) - half), vec2(half, half), OBJECT_CRATE, chunk);
    } else if ((feature == LAND_FLAT && roll > 1.0f - tune.platform_chance) || (feature == LAND_POOL && roll < tune.platform_chance)) {
        const float mid = x0 + chunk_w * 0.5f;
        blocks_add(&w->objects, vec2(feature == LAND_POOL ? mid : x, w->land.base_y - tune.platform_height),
                   vec2(tune.platform_width * 0.5f, tune.platform_thickness * 0.5f), OBJECT_PLATFORM, chunk);
    }
```

<!-- from: arena/game/world_objects.c -->
```c
bool object_shot(World *w, int index)
{
    Block *k = &w->objects.items[index];
    if (!k->active || k->kind != OBJECT_CRATE) return false;   /* a platform only stops the shot */
    world_crate_broken(w, k->tag);
    particles_debris(&w->particles, k->pos, CRATE_SPARK, 10);
    shake_add(&w->shake, tune.trauma_enemy, 1.0f);
    world_emit(w, EVT_CRATE_BROKEN, 0, k->pos.x);
    world_add_score(w, tune.score_crate, k->pos.x);
    if (rng_float01(&w->rng) < tune.crate_pickup_chance) {
        world_drop_pickup(w, (PickupKind)rng_range(&w->rng, 0, PICKUP_KIND_COUNT), k->pos);
    }
    blocks_remove(&w->objects, index);
    return true;
}
```

## Broken crates that stay broken
A chunk made again from the seed is as the seed made it, so what the player changed is kept in a `WorldChanges`
(`systems/worldchanges.h`): a chunk, the thing's number in it and its new state, sorted by chunk. The arena numbers its
one object a chunk `CHUNK_CRATE` and records it `CRATE_BROKEN`; `place_chunk` above asks before it puts the crate in.
Full (4096 changes), it forgets the change farthest from the one being made.
<!-- from: arena/game/world_objects.c -->
```c
void world_crate_broken(World *w, long chunk)
{
    worldchanges_set(&w->changes, chunk, CHUNK_CRATE, CRATE_BROKEN);   /* (it never refuses: the policy forgets instead) */
}

bool world_crate_is_broken(const World *w, long chunk)
{
    int state = 0;
    return worldchanges_get(&w->changes, chunk, CHUNK_CRATE, &state) && state == CRATE_BROKEN;
}
```

## Far hills in parallax
`render/parallax.h` draws ridges of hills from a seed, sliding slower than the camera by `factor` (far ones slower). Drawn
before `camera_begin`, in screen units. The table is `const`, so each ridge is copied before a field is filled in.
`parallax_ridge_default()` is the middle ridge here, a start for a layer of your own.
<!-- from: arena/game/scenery.c -->
```c
void scenery_draw_ridges(Renderer *r, float camera_x)
{
    const float bottom = (float)GAME_HEIGHT;
    /* Far to near: slower, paler and sharper the farther away. */
    static const ParallaxRidge RIDGES[] = {
        { .seed = 11, .factor = 0.05f, .base_y = 840.0f, .height = 420.0f, .wavelength = 520.0f, .jagged = 0.95f,
          .fill = { 0.060f, 0.030f, 0.130f, 1.0f }, .line = { 0.65f, 0.40f, 1.0f, 0.55f }, .line_width = 2.5f },
        { .seed = 23, .factor = 0.14f, .base_y = 900.0f, .height = 270.0f, .wavelength = 400.0f, .jagged = 0.50f,
          .fill = { 0.030f, 0.040f, 0.120f, 1.0f }, .line = { 0.35f, 0.60f, 1.0f, 0.50f }, .line_width = 2.5f },
        { .seed = 37, .factor = 0.32f, .base_y = 960.0f, .height = 170.0f, .wavelength = 300.0f, .jagged = 0.10f,
          .fill = { 0.012f, 0.050f, 0.070f, 1.0f }, .line = { 0.25f, 0.85f, 0.70f, 0.45f }, .line_width = 2.5f },
    };
    for (size_t i = 0; i < sizeof RIDGES / sizeof RIDGES[0]; i++) {
        ParallaxRidge ridge = RIDGES[i];   /* a copy: the table is const, 'bottom' is filled in here */
        ridge.bottom = bottom;
        parallax_ridge_draw(r, &ridge, camera_x);
    }
}
```

## A pool of 2D shots
`physics/shots2d.h` is a ready pool of shots (first free slot), moved and retired at the screen's edge, and drawn as
streaks, hot streaks or colour-aid arrows in a `Shot2DLook` (`shot2d_look_default()`: cyan streaks). The examples keep
their own small pools; the engine's:
<!-- from: src/physics/shots2d.h -->
```c
/* Every slot free. */
void shots2d_clear(Shots2D *pool);
    ...
/* A new shot in the first free slot, or NULL if all are in use (the shot
 * simply does not happen). The returned pointer is into the pool (borrowed:
 * set kind, user, flags through it now). Every field is reset: prev_pos
 * starts at pos, so its first drawn frame does not slide in from wherever
 * the slot's last shot was, and last_hit is -1. */
Shot2D *shots2d_spawn(Shots2D *pool, Vec2 pos, Vec2 vel);
    ...
/* How many shots are alive, and how many of them have kind 'kind'. */
int shots2d_count(const Shots2D *pool);                 /* live shots */
    ...
int shots2d_count_kind(const Shots2D *pool, int kind);  /* live shots of one kind */
    ...
/* One tick: every live shot moves by vel * dt (prev_pos keeps where it
 * was); one more than 'margin' outside the area (0, 0)-(area.x, area.y) dies. */
void shots2d_update(Shots2D *pool, float dt, Vec2 area, float margin);
```

## Cover that is chipped away
`physics/cellwall.h` makes walls of cells with hit points from rows of text, chipped by box hits, erased by blasts:
<!-- from: src/physics/cellwall.h -->
```c
/* Empties '*cw' (no walls) and sets up the rows: 'rows' rows (kept between
 * 1 and CELLWALL_MAX_ROWS) of cells of size 'cell' with 'gap' between them,
 * centred on height 'y', each fresh cell with 'max_hp' hit points (raised
 * to 1 if less: a cell with 0 would be gone from the start). flash_time and
 * regen_time start at 0: set them after, if wanted. */
void cellwall_begin(CellWall *cw, float y, int rows, Vec2 cell, float gap, int max_hp);
    ...
/* Adds a wall centred on 'centre_x', its shape 'rows' strings (as many as
 * cellwall_begin was given: the array's length cannot be checked), top row
 * first: '#' is a cell, anything else none. The wall's width is the first
 * string's length; a shorter row has no cells past its end (it is never
 * read past its terminating '\0'), a longer one's extra characters are not
 * used, and a NULL row is a row of no cells. The strings are only read.
 * Returns its index, or -1 if there is no room, or 'shape' or its first
 * row is NULL, empty or too wide. */
int cellwall_add(CellWall *cw, float centre_x, const char *const *shape);
    ...
/* If a box (centre + full size) touches a living cell, damages one of them
 * by 'damage' and returns it (a pointer INTO the array); otherwise NULL.
 * 'from_below': the thing moves UP, so the lowest cell it touches is the one
 * it reached first; otherwise the highest. damage 0 = only a test. A cell
 * brought to 0 is noted in 'broken'. */
CellWallCell *cellwall_hit_box(CellWall *cw, Vec2 center, Vec2 size, int damage, bool from_below);
    ...
/* Removes every living cell the box (centre + full size) touches, noting
 * each in 'broken'. Returns how many. */
int cellwall_erase_box(CellWall *cw, Vec2 center, Vec2 size);
    ...
/* Removes every living cell whose centre is within 'radius' of 'center'
 * (0 or less: none), noting each in 'broken'. Returns how many. */
int cellwall_erase_circle(CellWall *cw, Vec2 center, float radius);
```

## Something that spreads
`physics/spread.h` is a grid of cells that something spreads over (a blight, fire): `spread_step` grows it by a chance a
tick, `spread_clear_area` clears round a point (a shot). The orbit example's swarm on the station's hull:
<!-- from: orbit/game/arms.c -->
```c
/* The ring was hit at 'at': the swarm there is cleared. */
static void hit_hull(World *w, Vec3 at)
{
    int u = 0, v = 0;
    station_hull_cell(w->station.spin, at, &u, &v);
    const int cleared = spread_clear_area(&w->station.swarm, u, v, tune.shot_scrub);
    if (cleared <= 0) return;
    particles3_motes(&w->fx, at, SWARM_SPARK, 4.0f, 6);
    world_emit(w, EVT_HULL_SCRUBBED, cleared, at);
    world_add_score(w, tune.score_scrub * cleared, at);
}
```

## Stars streaming past
`render/starfield.h` draws a flat sky of star layers with twinkle, warp streaks, shooting stars, comets and dust, all from
hashes, in a style the game owns:
<!-- from: src/render/starfield.h -->
```c
/* Fills '*style' (out: every field written) with the engine's look, for an
 * 'area'-sized screen: three layers (300 far, 140, 54 near), blue-white
 * stars with some warm and a few red ones, a shooting star in about half
 * of each 6 seconds, a comet in about half of each 90, 36 motes of dust. A
 * game changes what it wants after. */
void starfield_style_default(StarfieldStyle *style, Vec2 area);
    ...
/* The stars of every layer, in the order of style->layers (the default's
 * farthest first). 'dot' may be NULL (small squares, no streaks). */
void starfield_draw_stars(Renderer *r, const StarfieldStyle *style, const StarfieldView *view, const Texture *dot);
    ...
/* The shooting stars of this moment (view->time). */
void starfield_draw_shooting_stars(Renderer *r, const StarfieldStyle *style, const StarfieldView *view);
    ...
/* The comet of this moment, if any (nothing without a dot). */
void starfield_draw_comets(Renderer *r, const StarfieldStyle *style, const StarfieldView *view, const Texture *dot);
    ...
/* The dust in front (nothing without a dot). */
void starfield_draw_dust(Renderer *r, const StarfieldStyle *style, const StarfieldView *view, const Texture *dot);
```

## Things carried, and a click on them
An `Inventory` holds what the hero carries; an `InventoryBar` places its row of slots on the screen (by a HUD anchor), and
`inventory_slot_at` says which slot the pointer is over. `inventory_bar_default()` is rooms' bar, a start for your own.
<!-- from: rooms/game/world.c -->
```c
    /* A click on the row of carried things is about that thing, not a place to walk to. */
    const InventoryBar bar = world_inventory_bar();
    const int slot = w->generated ? inventory_slot_at(&bar, vec2(in->mouse_x, in->mouse_y)) : -1;
    if (slot >= 0) {
        if (in->mouse_pressed[INPUT_MOUSE_LEFT] && slot < w->carried.count && w->carried.items[slot] == ITEM_KEY) {
            speech_say(&w->said, "A KEY. IT MUST OPEN SOMETHING", tune.speech_time);
        }
        return;
    }
```

## The HUD on the screen's corners
`hud_text` puts a line of text at one of nine anchors (`ui/hud.h`); the arena reads each item's anchor from the tuning
file, so the HUD can move without code. `hud_size` grows the text for the large HUD.
<!-- from: arena/game/world_draw.c -->
```c
    const float m = tune.hud_margin, top = tune.hud_text_y;
    const float size = hud_size(r, tune.hud_text_size, tune.hud_large_scale);
    const HudAnchor score = (HudAnchor)tune.hud_score_anchor, hi = (HudAnchor)tune.hud_hiscore_anchor, wave = (HudAnchor)tune.hud_wave_anchor;
    ...
    hud_text(r, score, m, top, 0, text, size, HUD_COLOR);
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    hud_text(r, hi, m, top, 0, text, size, HUD_DIM);
    snprintf(text, sizeof text, "WAVE %d   LIVES %d", w->wave, w->lives);
    hud_text(r, wave, m, top, 0, text, size, HUD_COLOR);
```

## A 2D frame
The order of a 2D `world_draw`: what is behind the world in screen units (the sky, the menus' lights, the far hills), then
the world through the camera, then the HUD.
<!-- from: arena/game/world_draw.c -->
```c
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    /* Behind everything, in screen coordinates: the sky, the drifting
     * lights, then the far hills (which slide as the camera moves). */
    const float camera_x = lerpf(w->camera.prev_pos.x, w->camera.pos.x, alpha);
    scenery_draw_sky(r, w->time);
    backdrop_draw(r, art, ui_tick, alpha, tune.backdrop_field_strength, NULL);
    scenery_draw_ridges(r, camera_x);

    /* THE WORLD, through the camera: everything from here to camera_end is
     * given in world coordinates. Only the land in view is drawn. */
    /* Screen shake (render/shake.h): trauma squared, scaled by the accessibility setting. */
    camera_begin(&w->camera, r, alpha, shake_offset(&w->shake, tune.shake_max, w->shake_strength, w->time));
    Vec2 view_min, view_max;
    camera_view(&w->camera, &view_min, &view_max);
    const GroundStyle land = {
        .land_line = LAND_LINE, .land_fill = LAND_FILL, .water_line = WATER_LINE, .water_fill = WATER_FILL, .bridge = BRIDGE_COLOR,
        .line_width = tune.vector_line_width, .bottom = view_max.y + 40.0f,   /* (+40: the fill still covers the bottom when the screen shakes) */
        .time = w->time, .view_min = view_min.x - 100.0f, .view_max = view_max.x + 100.0f,
    };
    scenery_draw_trees(w, r, view_min.x, view_max.x);
    ground_draw_styled(&w->ground, r, &land);
    scenery_draw_growth(w, r, view_min.x, view_max.x);
    draw_objects(w, r);
    draw_pickups(w, r, art, alpha);
    draw_enemies(w, r, art, alpha);
    draw_player(w, r, alpha);
    particles_draw(&w->particles, r, alpha, art_dot(art));
    camera_end(r);   /* THE HUD, in screen coordinates: it never scrolls or shakes */
    draw_hud(w, r);
    draw_messages(w, r);
}
```

## A demo bot
The attract mode's player fills an `Input` from the World alone, as a player's keys would: `down`, `pressed` (down now,
not before) and the move axes. It keeps no state, so the same World always gets the same input.
<!-- from: sample/game/demo_bot.c -->
```c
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
```
