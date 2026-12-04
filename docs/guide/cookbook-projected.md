# Cookbook: a 3D projected game

Part of the guide to making a game on PerDia Arcade Engine: [the contents](../MAKING_A_GAME.md). A **projected** game is drawn in
perspective through the same 2D batch as a flat game: each point is projected to the screen (`render3d/view3d.h`,
`render3d/orient3d.h`), and since there is no depth buffer, everything is queued in a `Painter3` and drawn far to near.
It is the neon-vector look: glowing lines over dark fills, meshes as tables of numbers, cheap to draw, and every way up
if the camera rolls. A new projected game begins from the blank starter [`starter/`](../../starter/) (made by `tools/new_game.py`); the example to read is `orbit/` (a fighter round a ring station). Lands of hills, scattered trees
and the minimap have no example game; their snippets here are from the engine's tests (`tests/test_land3d.c`,
`tests/test_world3d.c`). Every snippet is checked by
`tools/check_docs.py`. The details are in [3D recipes](07-3d-recipes.md). The other cookbooks: [2D](cookbook-2d.md),
[every kind](cookbook-shared.md).

## I want ... (the table)
| I want | Header | Functions and types | Where a game does it |
|---|---|---|---|
| a camera with yaw and pitch | `render3d/view3d.h` | `View3`, `view3_init`, `view3_project`, `view3_depth` | `orbit/game/ship.c` |
| a camera that rolls | `render3d/orient3d.h` | `View3R`, `view3r_init`, `view3r_project`, `view3r_depth`, `view3r_sphere_visible` | `orbit/game/scene_draw.c` |
| a craft every way up | `render3d/orient3d.h` | `Quat`, `quat_mul`, `quat_from_axis_angle`, `quat_normalise`, `quat_nlerp`, `quat_to_basis`, `Basis3` | `orbit/game/flight.c` |
| 3D shapes as data | `render3d/mesh3d.h` | `Mesh3`, `Mesh3Face`, `Mesh3Line`, `MESH3_EDGES_ALL`, `Mesh3Style`, `mesh3_style_default` | `orbit/game/shapes.c` |
| to draw a turned mesh | `render3d/mesh3d_oriented.h` | `mesh3_draw_oriented`, `mesh3_draw_oriented_roll`, `Mesh3OrientedStyle`, `mesh3_oriented_style_default` | `orbit/game/scene_draw.c` |
| things drawn far to near | `render3d/painter3d.h` | `Painter3`, `painter3_clear`, `painter3_add`, `painter3_sort`, `Painter3Item` | `orbit/game/scene_draw.c` |
| walls that reach past the camera | `render3d/clip3d.h` | `view3r_line`, `view3r_triangle`, `view3_line`, `view3_triangle`, `mesh3_draw_clipped` | `orbit/game/scene_draw.c` |
| sparks, smoke and explosions | `render3d/particle3d.h` | `Particles3`, `particles3_init`, `particles3_explosion`, `particles3_update`, `particles3_add_to_painter`, `particle3_draw_roll` | `orbit/game/world.c`, `orbit/game/scene_draw.c` |
| fog with depth | `render3d/fog3d.h` | `fog3_linear`, `fog3_linear_reach` | `orbit/game/scene_draw.c` |
| stars and dust round the view | `render3d/sky3d.h` | `sky3_stars_default`, `sky3_draw_stars`, `sky3_dust_default`, `sky3_draw_dust` | `orbit/game/sky.c` |
| a camera that chases a craft | `render3d/chase3d.h` | `Chase3`, `Chase3Offset`, `chase3_offset_default`, `chase3_place`, `chase3_begin_tick`, `chase3_follow`, `chase3_eye_at`, `chase3_basis_at` | `orbit/game/flight.c` |
| a first-person, third-person, orbit or top camera, sized for its subject and switched with a blend | `render3d/rig3d.h` | `Rig3`, `rig3_init`, `rig3_fit`, `rig3_place`, `rig3_update`, `rig3_set_kind`, `rig3_eye_at`, `rig3_basis_at` | `labs/game/lab_rig3d.c`; [3D recipes](07-3d-recipes.md) |
| screen shake for a 3D eye | `render3d/shake3d.h` | `shake_offset3` | `orbit/game/scene_draw.c` |
| planets far away and big spheres sorted right | `render3d/farscale3d.h` | `FarScale3`, `farscale3_body`, `farscale3_sphere_key`, `farscale3_point_key`, `farscale3_sphere_hides` | `labs/game/lab_far_bodies.c` |
| 3D collisions and push-out | `physics/collide3d.h` | `sphere3_resolve_aabb`, `sphere3_resolve_sphere`, `segment3_closest_point` | `orbit/game/station.c`, `orbit/game/rocks.c` |
| fast shots that never pass through | `physics/collide3d.h` | `sweep3_sphere_sphere`, `Sphere3`, `Hit3` | `orbit/game/arms.c` |
| shots that lead a moving target | `physics/aim3d.h` | `aim3_solution`, `Aim3Shot`, `aim3_shot_default` | `orbit/game/foes.c` |
| a target lock and its sight | `physics/aim3d.h`, `ui/reticle.h` | `aim3_lock_update`, `Aim3Lock`, `reticle_brackets`, `reticle_lead`, `reticle_progress`, `reticle_style_default` | `orbit/game/arms.c`, `orbit/game/hud_draw.c` |
| homing | `render3d/math3d.h` | `vec3_turn_towards`, `vec3_steer_keep_speed`, `vec3_steer_set_speed` | `orbit/game/foes.c`, `orbit/game/arms.c` |
| a radar | `ui/radar.h`, `ui/blip.h` | `radar_begin`, `radar_segment`, `radar_blips`, `radar_marker`, `HudBlip`, `RadarStyle`, `radar_style_default` | `orbit/game/hud_draw.c` |
| a map of the whole world | `ui/minimap.h` | `minimap_place`, `minimap_cells`, `minimap_blips`, `minimap_frame` | `tests/test_world3d.c` |
| a land of hills and sea that wraps | `physics/heightmap.h` | `HeightMap`, `HeightMapShape`, `heightmap_shape_default`, `heightmap_generate`, `heightmap_height_at`, `heightmap_tile_is_sea` | `tests/test_world3d.c` |
| to draw that land | `render3d/landdraw.h` | `landdraw_queue`, `landdraw_tile`, `LandTileStyle`, `LandTileLook`, `landdraw_tile_look_default`, `landdraw_slope_light` | `tests/test_world3d.c` |
| trees and rocks scattered over it | `physics/scatter.h` | `ScatterRules`, `scatter_rules_default`, `scatter_plant`, `scatter_grid_build`, `scatter_grid_hit` | `tests/test_world3d.c` |
| a world that wraps round | `physics/wrap.h` | `wrap_floor`, `wrap_delta_round`, `wrap_near_round_xz` | [3D recipes](07-3d-recipes.md) |
| a world bigger than a float holds | `render3d/dvec3.h` | `DVec3`, `dvec3_relative`, `DVec3Origin`, `dvec3_origin_follow`, `dvec3_origin_local` | `labs/game/lab_dvec3.c` |
| upright pictures in the world | `render3d/billboard.h` | `billboard3_draw`, `billboard3_draw_roll` (a camera that rolls) | [3D recipes](07-3d-recipes.md) |
| weapons with ammo and levels | `systems/rack.h` | `Rack`, `rack_init`, `rack_set_slot`, `rack_add`, `rack_select`, `rack_cycle`, `rack_spend`, `rack_upgrade` | `orbit/game/arms.c`, `orbit/game/loot.c` |
| things carried | `ui/inventory.h` | `Inventory`, `inventory_add`, `inventory_clear`, `inventory_draw_slots` | `orbit/game/loot.c` |
| mouse-look | `game/game_info.h` | `GAME_MOUSE_LOOK`, `Input.mouse_dx`, `GAME_FRAME_INPUT` | `orbit/game/game_info.h`, `orbit/game/flight.c` |
| to know how full the batch is | `render/renderer.h` | `renderer_stats`, `RendererStats` | [2D recipes](06-2d-recipes.md) |
| planets: lit spheres and their rings | `render3d/sphere3d.h` | `sphere3_project`, `sphere3_draw_lit`, `Sphere3Style`, `sphere3_draw_rings_back`, `sphere3_draw_rings_front`, `Sphere3Rings`, `sphere3_surface_line` | `labs/game/lab_sphere3d.c` |
| a tilted map, and picking with the pointer | `render3d/view3d.h`, `render3d/pick3d.h` | `view3_set_ortho`, `view3_scale`, `view3_screen_ray`, `view3_screen_ground`, `view3_pick_nearest` | `labs/game/lab_ortho_pick.c` |
| a wider view at speed, a jump tunnel | `render3d/speedfx3d.h` | `speedfx3_fov`, `speedfx3_fov_log`, `SpeedFx3Fov`, `speedfx3_fov_follow`, `speedfx3_fov_at`, `SpeedFx3Tunnel`, `speedfx3_draw_spool`, `speedfx3_draw_jump`, `speedfx3_draw_tunnel` | `labs/game/lab_speedfx.c` |
| a cockpit frame and dash gauges | `ui/cockpit.h` | `CockpitStyle`, `cockpit_style_default`, `CockpitPose`, `CockpitReadings`, `cockpit_draw_frame`, `cockpit_draw_gauges` | `labs/game/lab_cockpit.c` |

## The camera
A `View3R` is a perspective camera that can roll: an eye, a `Basis3` (right, up, forward), a field of view, the screen's
size and middle, and a near distance. `view3r_project` turns a world point into a screen point (false behind the camera),
`view3r_depth` gives how far ahead it is. A game without roll uses `View3` (`view3_init`, yaw and pitch).
<!-- from: orbit/game/scene_draw.c -->
```c
void scene_view(View3R *v, Vec3 eye, const Basis3 *basis)
{
    view3r_init(v, eye, basis, tune.camera_fov, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT),
                vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), tune.camera_near);
}
```

## A craft every way up
A full orientation is a quaternion (`Quat`, `render3d/orient3d.h`): turns about the craft's own axes are multiplied on
the right, and the result is normalised once a tick so it never drifts. `quat_to_basis` gives the right, up and forward
axes; `quat_nlerp` blends the last two ticks for drawing.
<!-- from: orbit/game/flight.c -->
```c
/* The turns of this tick, in radians: yaw right, pitch down, roll right. */
static Vec3 turns(const World *w, const Input *in, float dt)
{
    const float turn = ship_def(w->ship)->turn;
    const float mouse = tune.mouse_turn * w->mouse_speed;
    const float invert = w->invert_pitch ? -1.0f : 1.0f;
    const float yaw = (in->mouse_dx * mouse + in->axis[AXIS_LOOK_X] * tune.turn_rate * dt) * turn;
    const float pitch = (in->mouse_dy * mouse + in->axis[AXIS_LOOK_Y] * tune.turn_rate * dt) * turn * invert;
    const float roll = in->axis[AXIS_ROLL] * tune.roll_rate * turn * dt;
    const float most = tune.turn_max * dt;   /* a flick of the mouse turns no faster than this */
    return vec3(clampf(yaw, -most, most), clampf(pitch, -most, most), roll);
}

static void steer(Fighter *f, Vec3 t)
{
    /* Each turn about the fighter's OWN axis: multiplied on the right
     * (render3d/orient3d.h). Rolling right is a negative turn about +z. */
    Quat q = f->q;
    q = quat_mul(q, quat_from_axis_angle(vec3(0.0f, 1.0f, 0.0f), t.x));
    q = quat_mul(q, quat_from_axis_angle(vec3(1.0f, 0.0f, 0.0f), t.y));
    q = quat_mul(q, quat_from_axis_angle(vec3(0.0f, 0.0f, 1.0f), -t.z));
    f->q = quat_normalise(q);   /* once a tick: the length never drifts */
}
```

## Meshes as data
A `Mesh3` only points at `static const` tables of points, lines and faces (it borrows them: nothing is copied or
freed). Each face names three points, two palette colours and which of its edges to outline, so a four-sided face split
in two shows no diagonal.
<!-- from: orbit/game/shapes.c -->
```c
static const Vec3 LANCER_POINTS[] = {
    { 0.0f, 0.0f, 3.0f },
    { 0.0f, 0.42f, 0.4f },
    { -0.6f, 0.0f, -0.2f },
    { 0.6f, 0.0f, -0.2f },
    { -2.4f, -0.1f, -1.5f },
    { 2.4f, -0.1f, -1.5f },
    { -0.48f, 0.0f, -1.8f },
    { 0.48f, 0.0f, -1.8f },
    { 0.0f, 1.0f, -1.9f },
    { 0.0f, -0.3f, -1.6f },
};
static const Mesh3Line LANCER_LINES[] = {
    { 0, 1, 2 },
};
static const Mesh3Face LANCER_FACES[] = {
    { 0, 1, 2, 0, 1, MESH3_EDGES_ALL },
    { 0, 3, 1, 0, 1, MESH3_EDGES_ALL },
    { 1, 8, 6, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 6, 2, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 1, 3, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 1, 7, 8, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
    { 6, 4, 2, 3, 2, MESH3_EDGES_ALL },
    { 5, 7, 3, 3, 2, MESH3_EDGES_ALL },
    { 4, 6, 2, 0, 2, MESH3_EDGES_ALL },
    { 7, 5, 3, 0, 2, MESH3_EDGES_ALL },
    { 0, 2, 9, 0, 1, MESH3_EDGES_ALL },
    { 0, 9, 3, 0, 1, MESH3_EDGES_ALL },
    { 2, 6, 9, 0, 1, MESH3_EDGES_ALL },
    { 3, 9, 7, 0, 1, MESH3_EDGES_ALL },
    { 6, 8, 7, 0, 1, MESH3_EDGE_AB | MESH3_EDGE_BC },
    { 6, 7, 9, 0, 1, MESH3_EDGE_BC | MESH3_EDGE_CA },
};
const Mesh3 LANCER_MESH = { LANCER_POINTS, (int)SDL_arraysize(LANCER_POINTS), LANCER_LINES, (int)SDL_arraysize(LANCER_LINES), LANCER_FACES, (int)SDL_arraysize(LANCER_FACES) };
```

## Drawing a turned mesh
`mesh3_draw_oriented_roll` draws a mesh at a place, a size and a basis through a rolling camera, lit by one light, with
back faces culled for a closed shape. The style is a value made per draw (or `mesh3_oriented_style_default()` with the
palette and the two switches set; its base is `mesh3_style_default()`, the same for `mesh3_draw`).
<!-- from: orbit/game/scene_draw.c -->
```c
/* A style for an oriented mesh: its palette, lit by the sun, culled if closed. */
static Mesh3OrientedStyle style_for(const Mesh3 *mesh, const Color *palette, float brightness)
{
    return (Mesh3OrientedStyle){
        .base = { .palette = palette, .line_width = 2.0f, .line_ref_depth = tune.line_ref_depth, .brightness = brightness, .light = &LIGHT, .ambient = 0.35f },
        .cull_back = shapes_closed(mesh),
        .light_one_side = shapes_closed(mesh),
    };
}
    ...
static void draw_fighter(const World *w, Renderer *r, const View3R *v, float alpha)
{
    const Fighter *f = &w->fighter;
    float lit = 1.0f;
    if (f->invuln > 0.0f) lit = r->style.reduce_flashing ? 0.5f : (SDL_fmodf(f->invuln, 0.2f) < 0.1f ? 0.3f : 1.0f);
    const Basis3 b = flight_basis_at(f, alpha);
    const Mesh3 *mesh = shapes_fighter(w->ship);
    const Mesh3OrientedStyle style = style_for(mesh, shapes_fighter_palette(w->ship), lit * (f->hit_flash > 0.0f ? 1.8f : 1.0f));
    mesh3_draw_oriented_roll(r, v, mesh, vec3_lerp(f->prev_pos, f->pos, alpha), ship_def(w->ship)->draw_scale * tune.fighter_size, &b, &style);
}
```

## The painter: far to near
There is no depth buffer, so a frame queues every visible thing in a `Painter3` with its depth, a kind and an index,
sorts it, and draws from the back. The painter is large, so it lives in `static` memory, touched only by `world_draw`.
<!-- from: orbit/game/scene_draw.c -->
```c
/* This frame's list: big, so in static memory; only world_draw touches it. */
static Painter3 painter;
```

Queueing: each pool's live things that the camera can see (`view3r_sphere_visible` also drops what is too far):
<!-- from: orbit/game/scene_draw.c -->
```c
/* Everything that might show, into the list. */
static void queue_moving(const World *w, const View3R *v, float alpha)
{
    for (int i = 0; i < FOE_MAX; i++) {
        const Foe *f = &w->foes[i];
        const Vec3 p = vec3_lerp(f->prev_pos, f->pos, alpha);
        if (f->active && view3r_sphere_visible(v, p, foes_radius(f->kind) * 2.0f, tune.fog_end * 2.0f)) painter3_add(&painter, view3r_depth(v, p), DRAW_FOE, (Uint32)i);
    }
    for (int i = 0; i < ROCK_MAX; i++) {
        const Rock *k = &w->rocks[i];
        const Vec3 p = vec3_lerp(k->prev_pos, k->pos, alpha);
        if (k->active && view3r_sphere_visible(v, p, rocks_radius(k->size) * 1.3f, tune.fog_end * 2.0f)) painter3_add(&painter, view3r_depth(v, p), DRAW_ROCK, (Uint32)i);
    }
```

The frame: the sky first (it is behind everything), then the queue, sorted, drawn item by item, and the HUD last:
<!-- from: orbit/game/scene_draw.c -->
```c
void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    (void)art;
    (void)ui_tick;
    const Basis3 basis = chase3_basis_at(&w->cam, alpha);
    View3R view;
    scene_view(&view, vec3_add(chase3_eye_at(&w->cam, alpha), shake(w, &basis)), &basis);

    sky_stars(r, &view, 1.0f, w->time);
    sky_planet(r, &view, 1.0f);
    sky_dust(r, &view, w->fighter.alive ? w->fighter.vel : vec3(0.0f, 0.0f, 0.0f));

    const float spin = lerpf(w->station.prev_spin, w->station.spin, alpha);
    painter3_clear(&painter);
    queue_panels(&view, spin);
    queue_hub(&view);
    queue_moving(w, &view, alpha);
    painter3_sort(&painter);
    for (int k = 0; k < painter.count; k++) draw_item(w, r, &view, &painter.items[k], alpha);
    draw_station_lights(r, &view, spin, w->time);
    hud_draw(w, r, &view, alpha);
}
```

## Walls the camera flies through
A triangle or line that passes behind the camera cannot be projected whole. `render3d/clip3d.h` cuts it at the near
plane and draws the part in front (`view3r_triangle`, `view3r_line`; `mesh3_draw_clipped` for a mesh). A panel facing
away from the eye is skipped before it is queued (back-face culling):
<!-- from: orbit/game/scene_draw.c -->
```c
static void queue_panels(const View3R *v, float spin)
{
    const float half = tune.station_tube * SDL_PI_F / (float)HULL_V + tune.station_ring * SDL_PI_F / (float)HULL_U;
    for (int u = 0; u < HULL_U; u++) {
        for (int k = 0; k < HULL_V; k++) {
            const Vec3 mid = station_hull_point(spin, (float)u, (float)k, 0.0f);
            /* Back-face culling: a panel facing away from the eye is hidden by the tube's near side. */
            if (vec3_dot(station_hull_normal(spin, (float)u, (float)k), vec3_sub(v->base.eye, mid)) <= 0.0f) continue;
            if (!view3r_sphere_visible(v, mid, half, tune.fog_end * 2.0f)) continue;
            painter3_add(&painter, view3r_depth(v, mid), DRAW_PANEL, (Uint32)(u * HULL_V + k));
        }
    }
}
```

## Effects: sparks, glows and smoke
A `Particles3` pool lives in the World with its own random generator, so effects never change the rules' randomness. The
rules spawn effects; each tick moves them; the drawing queues them into the painter so they sort with the scene.
<!-- from: orbit/game/world.c -->
```c
    rng_seed(&w->rng, s.seed, 1u);
    particles3_init(&w->fx, s.seed ^ 0x5EEDull);   /* effects have their own randomness */
```

<!-- from: orbit/game/world.c -->
```c
    particles3_update(&w->fx, dt, NULL, NULL);   /* space has no ground to stop them */
```

Spawned where something happens, and drawn through the painter:
<!-- from: orbit/game/arms.c -->
```c
/* A flak burst at 'at': every foe and rock within reach is hit. */
static int burst(World *w, Vec3 at, int damage)
{
    particles3_explosion(&w->fx, at, shapes_weapon_color(WEAPON_FLAK), tune.flak_radius * 0.3f, 30);
```

<!-- from: orbit/game/scene_draw.c -->
```c
    /* &v->base: a View3R's base gives exact depths (orient3d.h), all the painter needs. */
    particles3_add_to_painter(&w->fx, &painter, &v->base, DRAW_FX, 0.0f, alpha);
    ...
    case DRAW_FX:      particle3_draw_roll(&w->fx, i, r, v, alpha, scene_fog); break;
```

## Fog
A projected game fades things with distance by itself: one function of the depth, passed to the drawing calls that take
a fog callback, and used to dim colours.
<!-- from: orbit/game/scene_draw.c -->
```c
float scene_fog(float depth)
{
    return fog3_linear(depth, tune.fog_start, tune.fog_end, tune.fog_floor);   /* render3d/fog3d.h */
}
```

## Stars and dust
`render3d/sky3d.h` draws hashed stars all round the view and dust in boxes round the eye (it streaks with speed), in the
engine's default look or a game's own.
<!-- from: orbit/game/sky.c -->
```c
/* The stars and the dust are the engine's (render3d/sky3d.h), in its
 * default look, which is this game's. */
void sky_stars(Renderer *r, const View3R *v, float strength, float time)
{
    const Sky3Stars stars = sky3_stars_default(tune.sky_distance);
    sky3_draw_stars(r, v, &stars, strength, time);
}
    ...
void sky_dust(Renderer *r, const View3R *v, Vec3 vel)
{
    const Sky3Dust dust = sky3_dust_default(tune.dust_box, tune.dust_streak);
    sky3_draw_dust(r, v, &dust, vel);
}
```

## A camera that chases a craft
A `Chase3` eases after a craft's orientation and place, or sits rigid in it (a cockpit). Place it when the craft
spawns; each tick begin and follow; when drawing, ask for the blended eye and basis. The eye sits at a `Chase3Offset` in
the craft's frame; `chase3_offset_default()` is orbit's chase view (20 up, 72 behind).
<!-- from: orbit/game/flight.c -->
```c
void flight_camera(World *w, float dt)
{
    chase3_begin_tick(&w->cam);
    const Fighter *f = &w->fighter;
    if (!f->alive) return;   /* it stays where it was, looking at the wreck */
    /* CHASE eases after the fighter's turn (render3d/chase3d.h); the cockpit is rigid. */
    chase3_follow(&w->cam, f->q, f->pos, flight_camera_offset(w), tune.camera_follow, w->cockpit, dt);
}
```

## Screen shake for a 3D eye
`shake_offset3` (`render3d/shake3d.h`) turns the 2D shake into a move of the eye along the camera's right and up.
<!-- from: orbit/game/scene_draw.c -->
```c
/* Screen shake: a small offset of the eye from the "trauma" (squared, so
 * small knocks barely move it), times the accessibility setting
 * (render3d/shake3d.h). */
static Vec3 shake(const World *w, const Basis3 *b)
{
    return shake_offset3(&w->shake, tune.shake_max, w->shake_strength, w->time, b->right, b->up);
}
```

## Collisions and push-out
`physics/collide3d.h` answers collision questions with no state: a ball against a box, a sphere, a capsule. A
`resolve` function gives the push that moves the ball out.
<!-- from: orbit/game/station.c -->
```c
    /* The hub's walls: collide3d's push-out for a ball and a box. */
    for (int k = 0; k < STATION_WALLS; k++) {
        Vec3 push;
        if (!sphere3_resolve_aabb((Sphere3){ *pos, radius }, station_wall(k), &push)) continue;
        *pos = vec3_add(*pos, push);
        const float into = slide(vel, vec3_normalise(push, vec3(0.0f, 1.0f, 0.0f)));
        hardest = SDL_max(hardest, into);
    }
```

## Fast shots that never pass through
A shot that moves further in a tick than its target is wide is swept: `sweep3_sphere_sphere` gives the share of the move
(`hit.t`) where the moving ball first touches. The nearest hit wins.
<!-- from: orbit/game/arms.c -->
```c
/* What the shot's path this tick meets first: a foe (kind 1), a rock (2),
 * the station (3), or nothing (0). '*index' and '*t' say which and where. */
static int first_hit(const World *w, const Shot *s, int *index, float *t)
{
    const Vec3 move = vec3_sub(s->pos, s->prev_pos);
    const Sphere3 ball = { s->prev_pos, tune.shot_radius };
    int what = 0;
    *t = 2.0f;
    Hit3 hit;
    for (int i = 0; i < FOE_MAX; i++) {
        const Foe *f = &w->foes[i];
        if (!f->active || !sweep3_sphere_sphere(ball, move, (Sphere3){ f->pos, foes_radius(f->kind) }, &hit) || hit.t >= *t) continue;
        *t = hit.t;
        *index = i;
        what = 1;
    }
    for (int i = 0; i < ROCK_MAX; i++) {
        const Rock *r = &w->rocks[i];
        if (!r->active || !sweep3_sphere_sphere(ball, move, (Sphere3){ r->pos, rocks_radius(r->size) }, &hit) || hit.t >= *t) continue;
        *t = hit.t;
        *index = i;
        what = 2;
    }
```

## Shots that lead a moving target
`aim3_solution` finds the direction to fire so a shot of a given speed meets a target moving at its velocity (with
gravity if the shot has it). False: it cannot be reached. `aim3_shot_default()` is the foes' bolt here (900, no gravity,
2.2 s), to change.
<!-- from: orbit/game/foes.c -->
```c
static void raider_fire(World *w, Foe *f, Vec3 to_fighter, float dist)
{
    const Fighter *p = &w->fighter;
    if (f->fire_cooldown > 0.0f || !p->alive || dist > tune.raider_fire_range) return;
    if (vec3_dot(f->heading, vec3_scale(to_fighter, 1.0f / SDL_max(dist, 0.001f))) < SDL_cosf(tune.raider_fire_cone)) return;
    const Vec3 from = vec3_add(f->pos, vec3_scale(f->heading, tune.raider_size * 2.0f));
    const Aim3Shot shot = { tune.bolt_speed, 0.0f, tune.bolt_life };   /* no gravity: the lead is all it solves */
    Vec3 dir;
    if (!aim3_solution(from, f->vel, p->pos, p->vel, shot, &dir)) return;
```

## A target lock and its sight
`aim3_lock_update` picks the target in a cone ahead, holds it for the lock time, and solves the lead; `ui/reticle.h`
draws the brackets closing in and the lead ring, in a `ReticleStyle` (`reticle_style_default()` is orbit's, below).
<!-- from: orbit/game/arms.c -->
```c
    /* The lock: every foe a candidate, the nose the guns' direction. */
    Aim3Candidate targets[FOE_MAX];
    foes_candidates(w, targets);
    const Basis3 b = flight_basis(f);
    const Aim3Shot shot = { arms_shot_speed((WeaponId)w->rack.selected), 0.0f, tune.pulse_life * 2.0f };
    const float cone = f->alive ? tune.lock_cone : 0.0f;   /* a cone of 0: no target */
    aim3_lock_update(&w->lock, targets, FOE_MAX, f->pos, f->vel, b.forward, cone, tune.lock_range, tune.lock_time, shot, dt);
    if (w->lock.locked && !w->lock_was_locked) world_emit(w, EVT_TARGET_LOCKED, (int)w->foes[w->lock.target].kind, w->lock.at);
    w->lock_was_locked = w->lock.locked;
```

<!-- from: orbit/game/hud_draw.c -->
```c
    const Aim3Lock *lock = &w->lock;
    if (lock->target < 0 || !view3r_project(v, lock->at, &s, NULL)) return;
    /* The lock sight (ui/reticle.h) in this HUD's style: plain lines, no word. */
    const ReticleStyle style = {
        .seeking = color_scale(HUD_COLOR, 0.8f), .locked = LOCK_COLOR, .width = 2.5f, .arm = 0.45f,
        .lead = LOCK_COLOR, .lead_radius = 12.0f, .lead_width = 2.0f, .lead_segments = 16,
    };
    const float k = lock->locked ? 1.0f : reticle_progress(lock, tune.lock_time);
    reticle_brackets(r, s, lerpf(70.0f, 30.0f, k), lock->locked, &style);
    if (lock->locked && lock->solved) {
        Vec2 lead;
        if (view3r_project(v, reticle_lead_point(pos, lock->at, lock->aim), &lead, NULL)) reticle_lead(r, lead, &style);
    }
```

## Homing
`vec3_turn_towards` turns a direction a share of the way towards another; `vec3_steer_keep_speed` does it to a velocity
and keeps its speed (a seeker missile).
<!-- from: orbit/game/foes.c -->
```c
/* Turns 'f' a share of the way towards 'want' (length 1), banking into the turn. */
static void turn_towards(Foe *f, Vec3 want, float rate, float dt)
{
    const Vec3 before = f->heading;
    f->heading = vec3_turn_towards(before, want, rate, dt, before);   /* render3d/math3d.h */
    const float side = vec3_dot(vec3_cross(before, f->heading), vec3(0.0f, 1.0f, 0.0f)) / SDL_max(dt, 0.0001f);
    f->bank = lerpf(f->bank, clampf(side * tune.foe_bank, -1.2f, 1.2f), SDL_min(1.0f, 4.0f * dt));
}
```

<!-- from: orbit/game/arms.c -->
```c
/* A seeker turns towards its foe, a share of the way each tick. */
static void steer_seeker(const World *w, Shot *s, float dt)
{
    if (s->target < 0 || !w->foes[s->target].active) return;
    s->vel = vec3_steer_keep_speed(s->vel, vec3_sub(w->foes[s->target].pos, s->pos), tune.seeker_turn, dt);   /* render3d/math3d.h */
}
```

## A radar
`ui/radar.h` draws a radar centred on a craft, in its own axes: blips clamped to the rim, with a stalk for height. The
blips are a local array, gone when the function returns. `radar_style_default()` is this look with orbit's size and
range, to change a field of.
<!-- from: orbit/game/hud_draw.c -->
```c
    const Basis3 b = flight_basis_at(f, alpha);
    Radar radar;
    radar_begin(&radar, r, c, vec3_lerp(f->prev_pos, f->pos, alpha), &b, &style);
    /* The station's ring, as the fighter sees it. */
    for (int s = 0; s < 32; s++) {
        const float a0 = (float)s / 32.0f * 2.0f * SDL_PI_F, a1 = (float)(s + 1) / 32.0f * 2.0f * SDL_PI_F;
        radar_segment(&radar, r, vec3(tune.station_ring * SDL_cosf(a0), 0.0f, tune.station_ring * SDL_sinf(a0)),
                      vec3(tune.station_ring * SDL_cosf(a1), 0.0f, tune.station_ring * SDL_sinf(a1)), 1.5f, color_scale(HUD_COLOR, 0.5f));
    }
    /* The foes, then the pickups: a blip each (a local array, gone when the function returns). */
    HudBlip blips[FOE_MAX + PICKUP_MAX];
    int count = 0;
    for (int i = 0; i < FOE_MAX + PICKUP_MAX; i++) {
        const bool foe = i < FOE_MAX;
        if (foe ? !w->foes[i].active : !w->pickups[i - FOE_MAX].active) continue;
        blips[count++] = (HudBlip){ .pos = foe ? w->foes[i].pos : w->pickups[i - FOE_MAX].pos,
                                    .color = foe ? shapes_foe_color(w->foes[i].kind) : CELL_COLOR, .size = foe ? 7.0f : 5.0f };
    }
    radar_blips(&radar, r, blips, count, &style);
    radar_marker(&radar, r, &style);
```

## A map of the whole world
`ui/minimap.h` draws the whole wrapping world in a HUD corner: placed with `minimap_place`, a back, cells from a callback,
places and blips, a frame. A `Minimap` is a small value made each frame; the callback says what is at each block.
<!-- from: tests/test_land3d.c -->
```c
/* The minimap's question: is block (x, y) sea? (Land is left dark.) */
static bool hills_map_cell(const void *ctx, int x, int y, Color *color)
{
    const HeightMap *m = ctx;
    const int step = m->size / HILLS_MAP_CELLS;   /* corners per block */
    if (!heightmap_tile_is_sea(m, x * step, y * step)) return false;
    *color = HILLS_MAP_SEA;
    return true;
}

/* The whole world in the HUD's top right corner: sea, pads, the craft. */
static void hills_minimap(Renderer *r, const Hills *h, Vec3 craft, float right, float top)
{
    const Minimap map = minimap_place(right, top, 200.0f, h->map.size, heightmap_world_size(&h->map));
    minimap_back(&map, r, (Color){ 0.0f, 0.0f, 0.0f, 0.9f });
    minimap_cells(&map, r, HILLS_MAP_CELLS, hills_map_cell, &h->map);
    for (int p = 0; p < h->map.pad_count; p++) {
        renderer_rect(r, minimap_corner(&map, h->map.pads_i[p], h->map.pads_j[p]), 5.0f, 5.0f, HILLS_PAD);
    }
    const HudBlip me = { .pos = craft, .color = HILLS_FRAME, .size = 6.0f };
    minimap_blips(&map, r, &me, 1);
    minimap_frame(&map, r, 1.5f, HILLS_FRAME);
}
```

## A land of hills and sea
`physics/heightmap.h` makes a wrapping height map from a seed and a `HeightMapShape` (noise, sea level, pads); a
`HeightMap` is big, so keep it in the World or in static memory. `heightmap_height_at` is the ground under a point.
`heightmap_shape_default()` is a first world, a shape to change a field or two of. No example here flies
over a land: the worked example of this recipe and the next two is `tests/test_land3d.c`, a small land put together as
a game would and checked with no window.
<!-- from: tests/test_land3d.c -->
```c
/* The land part of a game's World. A HeightMap alone is 256 KB, so a Hills
 * (like the World round it) lives in static memory, never on the stack. */
typedef struct Hills {
    HeightMap   map;
    ScatterSpot trees[HILLS_TREE_MAX];   /* where each tree stands: the game's array */
    int         tree_count;
    ScatterGrid grid;                    /* the trees sorted into buckets, for hit tests */
    bool        burnt[HILLS_TREE_MAX];   /* the game's own state of each tree */
} Hills;

static Hills g_hills;

/* A new land and its woods from one seed: the same seed, the same world. */
static void hills_make(Hills *h, Uint64 seed)
{
    HeightMapShape shape = heightmap_shape_default();   /* a green, rolling world... */
    shape.size = 128;                                   /* ...made smaller, */
    shape.sea_share = 0.2f;                             /* with more sea */
    shape.outposts = 4;                                 /* and fewer landing pads */
    heightmap_generate(&h->map, seed, &shape);
...
```

## Drawing the land
`render3d/landdraw.h` queues the visible tiles into a `Painter3` (`landdraw_queue`), and draws one tile in the look the
game's `LandTileStyle` callback gives (`landdraw_tile`). The callback picks colours by height, sea and pad, lit by the
slope and faded by the fog (`render3d/fog3d.h`); it may start each `LandTileLook` from `landdraw_tile_look_default()`.
The game's own things go into the same painter, so the land and what stands on it are drawn far to near together.
<!-- from: tests/test_land3d.c -->
```c
/* What the tile look reads: handed to landdraw_tile as its 'ctx'. */
typedef struct HillsLook {
    const HeightMap *map;
    float            time;   /* seconds: the sea's lines shimmer with it */
} HillsLook;

/* The look of one land tile (a LandTileStyle): pads gold, the sea blue and
 * shimmering, hills green lit by their slope, all faded by the fog. */
static bool hills_tile_look(const void *ctx, const LandTile *t, LandTileLook *look)
{
    const HillsLook *c = ctx;
    const HeightMap *m = c->map;
    const float lit = fog3_linear_reach(t->depth, landdraw_reach(HILLS_TILES_AHEAD, m->tile), 0.55f, 1.0f);
    if (lit <= 0.0f) return false;   /* lost in the fog: not drawn */
    *look = landdraw_tile_look_default();
    const float slope = landdraw_slope_light(t, m->tile, vec3(-0.45f, 0.8f, 0.4f));
    if (heightmap_pad_at(m, t->i, t->j) >= 0) {
        look->line = HILLS_PAD;
    } else if (heightmap_tile_is_sea(m, t->i, t->j)) {
        const float wave = 0.55f + 0.45f * SDL_sinf(c->time * 1.3f + (float)t->i * 0.7f + (float)t->j * 0.45f);
        look->line = color_scale(HILLS_SEA_LINE, wave);
        look->fill = HILLS_SEA_FILL;
    } else {
        look->line = color_scale(look->line, 0.4f + 0.6f * slope);
    }
    look->fill = color_scale(look->fill, lit);
    look->fill.a = 1.0f;   /* the fog dims the colour, never the cover */
    look->line = color_scale(look->line, lit);
    return true;
}

/* One frame of the land: queue the tiles, sort far to near, draw each. */
static void hills_draw(Renderer *r, Painter3 *p, const Hills *h, const View3 *v, float time)
{
    painter3_clear(p);
    landdraw_queue(p, &h->map, v, HILLS_TILES_AHEAD, HILLS_KIND_TILE);
    /* ...the game's craft, trees and shots are added here too, each by its depth... */
    painter3_sort(p);
    const HillsLook look = { .map = &h->map, .time = time };
    for (int k = 0; k < p->count; k++) {
        const Painter3Item *item = &p->items[k];
        if (item->kind == HILLS_KIND_TILE) landdraw_tile(r, &h->map, v, item->index, hills_tile_look, &look);
    }
}
```

## Trees and rocks scattered over the land
`physics/scatter.h` plants spots over a height map by a density noise (`ScatterRules`: not in the sea, not on steep
ground, not by pads) into a caller-owned array, and builds a coarse grid so a hit test looks only at the spots near a
point. `scatter_rules_default()` is woods on that world, salts clear of the height map's. What each spot is
(a tree, a rock) and whether it still stands stay the game's: the hit test asks through a callback.
<!-- from: tests/test_land3d.c -->
```c
...
    ScatterRules rules = scatter_rules_default();       /* woods, made thinner */
    rules.density = 0.4f;
    h->tree_count = scatter_plant(h->trees, HILLS_TREE_MAX, &h->map, seed, &rules);
    scatter_grid_build(&h->grid, h->trees, h->tree_count, &h->map, 4, HILLS_TREE_RADIUS);
...

/* What a tree is for a hit test: none once burnt, else an upright cylinder. */
static bool hills_tree_solid(const void *ctx, int n, float *radius, float *top)
{
    const Hills *h = ctx;
    if (h->burnt[n]) return false;
    *radius = HILLS_TREE_RADIUS;
    *top = h->trees[n].pos.y + HILLS_TREE_HEIGHT;
    return true;
}

/* True when a craft at 'p' has hit the ground or a standing tree. */
static bool hills_crashed(const Hills *h, Vec3 p)
{
    if (p.y <= heightmap_height_at(&h->map, p.x, p.z)) return true;
    return scatter_grid_hit(&h->grid, h->trees, p, hills_tree_solid, h) >= 0;
}
```

## Weapons with ammo and levels
A `Rack` (`systems/rack.h`) holds the weapons, their rounds, capacities and levels, and the one in hand. One weapon may be
unlimited. Orbit writes `capacity[]` and `unlimited[]` directly; `rack_set_slot(r, slot, capacity, unlimited)` does the
same for one slot, checked.
<!-- from: orbit/game/arms.c -->
```c
void arms_init(World *w)
{
    Rack *r = &w->rack;
    rack_init(r, WEAPON_COUNT, tune.weapon_levels, WEAPON_PULSE);
    r->unlimited[WEAPON_PULSE] = true;
    for (int k = 0; k < WEAPON_COUNT; k++) r->capacity[k] = tune.weapon_capacity[k];
    rack_add(r, WEAPON_SEEKER, ship_def(w->ship)->seekers);
    aim3_lock_clear(&w->lock);
    w->lock_was_locked = false;
}
    ...
static void choose(World *w, const Input *in)
{
    static const Action KEYS[WEAPON_COUNT] = { ACTION_WEAPON_1, ACTION_WEAPON_2, ACTION_WEAPON_3, ACTION_WEAPON_4 };
    for (int k = 0; k < WEAPON_COUNT; k++) {
        if (input_pressed(in, KEYS[k])) rack_select(&w->rack, k);
    }
    if (input_pressed(in, ACTION_NEXT_WEAPON)) rack_cycle(&w->rack, +1);
    if (input_pressed(in, ACTION_PREV_WEAPON)) rack_cycle(&w->rack, -1);
}
```

A crate fills a weapon, or levels it up when it is full:
<!-- from: orbit/game/loot.c -->
```c
    const int took = rack_add(&w->rack, (int)p->weapon, tune.crate_rounds[p->weapon]);
    if (took == 0) rack_upgrade(&w->rack, (int)p->weapon);   /* full already: a level up instead */
```

## Things carried
An `Inventory` (`ui/inventory.h`) holds what the player carries, up to its capacity, and draws its row of slots.
<!-- from: orbit/game/loot.c -->
```c
/* Flown into: a cell into the bay (if there is room), a crate into the rack. */
static bool collect(World *w, Pickup *p)
{
    if (p->kind == PICKUP_CELL) {
        if (w->cargo.count >= tune.cargo_max || !inventory_add(&w->cargo, PICKUP_CELL)) return false;   /* the bay is full: it stays out there */
        world_emit(w, EVT_CELL_TAKEN, w->cargo.count, p->pos);
        if (w->cargo.count == 1) speech_say(&w->radio, "SPINDLE: CELL ON BOARD. BRING IT TO THE DOCK", tune.radio_time);
        return true;
    }
    const int took = rack_add(&w->rack, (int)p->weapon, tune.crate_rounds[p->weapon]);
    if (took == 0) rack_upgrade(&w->rack, (int)p->weapon);   /* full already: a level up instead */
    world_emit(w, EVT_CRATE_TAKEN, (int)p->weapon, p->pos);
    return true;
}
```

## Mouse-look
`#define GAME_MOUSE_LOOK 1` in `game/game_info.h` captures the pointer in play; the rules read `Input.mouse_dx` and
`mouse_dy` each tick (the turns in "A craft every way up" above). A view that should turn between ticks also names a
`GAME_FRAME_INPUT` hook ([controls and settings](04-controls-and-settings.md)).
<!-- from: orbit/game/game_info.h -->
```c
/* While a game is played the engine captures the pointer, and the mouse's
 * motion (Input.mouse_dx / mouse_dy) turns the fighter. */
#define GAME_MOUSE_LOOK   1
```
