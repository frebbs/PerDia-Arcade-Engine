# 2D recipes: worlds, shots and pictures

Part of the guide to making a game on PerDia Arcade Engine: [the contents](../MAKING_A_GAME.md). For a **2D** game; [the 2D cookbook](cookbook-2d.md) is the short
route with code to copy. Side views, top-down rooms, a fixed shooter's field, and the pictures drawn in them.

**Screen shake** (`render/shake.h`). Embed a `Shake shake` in the World (cleared to zero it is the usual style). A knock:
`shake_add(&w->shake, tune.trauma_hit, 1.0f)` (the last number is the cap). Each tick: `shake_decay(&w->shake,
tune.trauma_decay, dt)`. Drawing: `camera_begin(&w->camera, r, alpha, shake_offset(&w->shake, tune.shake_max,
w->shake_strength, w->time))`, or `renderer_set_offset` for a game with no camera; the HUD is drawn after, unshaken. A 3D
game moves its eye: `shake_offset3(...)` in `render3d/shake3d.h`, with the camera's right and up. Set `shake.wobble =
SHAKE_WOBBLE_LAYERED` for the jittery wobble (give it `((float)tick + alpha) * GAME_TICK_DT` as the time), and
`shake.floor_zero = true` if a negative knock must stop at 0.

**Land with gravity.** Embed a `Ground` and give each thing a `GroundBody`; build the land with `ground_flat` and `ground_raise`; call
`ground_body_step` every tick with the game's `GroundBodyMove` numbers. Set `body.vel.x` to walk and `body.vel.y` negative to jump
(`arena/game/world.c`).

**Hills, water, bridges by hand.** `ground_raise(g, x0, x1, height, ramp)` makes a hill (wide ramp) or a plateau (narrow ramp);
`ground_water(g, x0, x1, depth)` digs a pool; `ground_bridge(g, x0, x1)` lays a deck over it. After `ground_body_step`, `body.in_water`
says a body fell in: the game decides what that costs (`arena/game/world.c`: a life, and back to the last safe place).

**A world longer than the screen.** Put a `Camera` in the World; each tick `camera_follow` it towards the player and keep it in
the world; draw the world between `camera_begin` and `camera_end` and the HUD after. Things that used the screen's edges (where
enemies arrive, when a shot is gone) use `camera_view` instead.

**Land generated as the game moves.** Fill a `LandRules` from the tuning file (heights, widths, how often each feature comes, a
seed); `ground_init` then `land_fill` at the start; `land_follow(ground, rules, camera.pos.x)` every tick. What is in a chunk
depends only on the seed and the chunk's number, so anything else the game puts in a chunk should be worked out the same way
(`arena/game/world_objects.c`).

**An object made of blocks.** Put a `Blocks` in the World. `blocks_add(blocks, pos, half_size, kind, tag)` places a solid box; call
`blocks_collide` after `ground_body_step` for everything that should be stopped by them; `blocks_on_path` for shots; `blocks_remove` when
the game takes one away. Draw each block by its `kind`.

**Changes to a generated world that last.** A chunk made again from the seed comes back as the seed made it; what the
player did to it (a crate broken, a cell dug, a block built) goes in a `WorldChanges` (`systems/worldchanges.h`) in the
World: `worldchanges_init(&w->changes, policy)` in `world_start`, `worldchanges_set(&w->changes, chunk, index, state)`
when the thing changes, and `worldchanges_get` (or `worldchanges_of_chunk` for all of a chunk's at once) while the chunk
is made, to put it back as it was left. The chunk is the game's number for the piece of world, the index the thing's
number inside it (made the same way every time), the state the game's own. It holds `WORLDCHANGES_MAX` (4096) changes;
the policy says what goes when it is full: `WORLDCHANGES_FORGET_FARTHEST` (from the change being made: what the player
left far behind; the arena's crates), `_OLDEST`, or `_NOTHING` (the new change is refused: `worldchanges_set` returns
false). `forgotten` counts what was lost. The record is about 96 KB: keep the World in static memory or the heap.

**A picture made of parts.** Write a table of `ShapePart`s (lines, boxes, fills, rings, triangles) in the shape's own units with its
origin where it stands, and `shape_draw` it anywhere at any size (the arena's crate and tree). A sprite can replace it later.

**Depth behind a side-view world (parallax).** Include `render/parallax.h`. Before `camera_begin`, in screen
coordinates: draw the sky (`renderer_rect_gradient`), then a few `ParallaxRidge` layers, the farthest first:
`parallax_ridge_draw(r, &ridge, camera_x)` with `camera_x` the camera's place between ticks
(`lerpf(camera.prev_pos.x, camera.pos.x, alpha)`). Give each layer its own `seed`, a small `factor` for a far one
(0.05) and a bigger one for a near one (0.3), a paler `fill` the farther it is, `jagged` near 1 for peaks and near 0
for hills, and `bottom` = the screen's height. For looks-only things IN the world (trees, grass, rocks) store
nothing: cut the world into slots, turn each slot's number into repeatable numbers with `parallax_hash01(slot, k)`
(is there one here, where in the slot, how big, which kind) and draw those in view; ask the land where they stand
(`ground_y_at`, `ground_kind_at`). Fill a shape dark and outline it bright, so near things hide far ones; use
`renderer_line` for the outlines of scenery (the bloom makes the glow) and keep `neon_line` for what matters. The
arena's `game/scenery.c` is the worked example, and `game/ship.c` shows a figure with two-bone limbs (`limb_joint`).

**How much fits.** A frame's batch holds 65536 vertices (a line is 6, a triangle 3, a glow 72); what does not fit is
not drawn, and that is the nearest part of a far-to-near scene. `renderer_stats(r).dropped` after drawing says how many
vertices were lost: keep it at 0 (log it in a Debug build) by drawing fewer tiles or outlining fewer edges.

**Something that spreads** (`physics/spread.h`): a grid of up to 256 x 256 cells, some blocked, a few taken; `spread_step` with your
Rng and a chance passes it on; `spread_clear_area` cleans it: a blight, a fire, a creeping fog.

**More of the world on screen.** `camera.zoom` below 1 shows more (the arena's `camera_zoom` in its tuning file).

**A top-down world bigger than the screen.** `map_generate` fills a `Tilemap` with rooms and corridors from a seed and gives
back the rooms; put the hero in `rooms[0]` and things in the others. Follow the hero with a `Camera` clamped to the map and draw
with `tilemap_draw_view` (`rooms/game/world.c`, ENDLESS mode). Mark things in cells with your own characters ('C' a chest) and
change them with `tilemap_set` when the game alters the world.

**Enemies that come round the walls; click to walk.** Keep a `FlowField` in the World; `flow_build` it for the hero's place when he
changes cell, and move each enemy along `flow_direction_body` (its half-size given: it lines a square body up with a corridor
before going in, so a maze of corridors one cell wide never catches it on a corner; `flow_direction` is the same for a point).
Send an enemy straight at the hero only when `tilemap_box_path_blocked` says its whole body has room. The same for point-and-click: on a click, `flow_build` a second field
for the clicked spot (`camera_to_world` of the mouse) and walk the hero along it (`rooms/game/world.c`: `use_mouse`, `goal_push`).

**Point and click: look, pick up, use, talk.** The parts are small and the game joins them (`rooms/game/world.c`, ENDLESS mode):
- *What is under the pointer:* `camera_to_world` of the mouse, then the map cell there (`tilemap_cell_at`, `tilemap_get`) or, for
  things placed freely, a `Blocks` list that nothing collides with (`blocks_at`). Show its name with `label_draw`.
- *Walk there on a click:* a `FlowField` to the clicked spot (above).
- *Pick up and carry:* an `Inventory` in the World, with the game's own enum of items; an `InventoryBar` says where its slots sit.
  Check `inventory_slot_at` for the mouse BEFORE treating a click as a place to walk to.
- *Use:* when the character reaches the thing, look in the inventory (`inventory_remove` returns whether he had it) and change
  the world (`tilemap_set`, `blocks_remove`).
- *Talk:* a `Speech` in the World; `speech_say` when something happens, `speech_update` every tick, `speech_draw` after
  `camera_end` at `camera_to_screen` of the character. Only the vector font's characters.

**A room with walls.** Write the room as rows of text (`#` wall, `.` floor, letters for your own marks), build it with
`tilemap_from_text`, move things with `tilemap_move`, stop shots with `tilemap_path_blocked` (`rooms/game/world.c`).

**Did a fast shot hit something?** `segment_point_distance(shot.prev_pos, shot.pos, thing.pos) <= radius` (`core/math.h`).

**Shots in 2D** (`physics/shots2d.h`). Keep a `Shots2D` (one per side: the player's, the enemies') in the World;
`shots2d_clear` at the start, `shots2d_spawn(&pool, pos, vel)` to fire (NULL when full: the shot does not happen; set
`kind`, `user` and `flags`, which are yours, on the slot it returns), `shots2d_update(&pool, dt, area, margin)` each tick.
Draw with `shots2d_draw(&pool, r, alpha, &look, SHOT2D_STREAK)` (or `SHOT2D_HOT` for enemy shots that must stand out,
and `SHOT2D_ARROW` when `r->style.colour_aid` is on), or one shot at a time with `shot2d_draw_streak / _hot / _arrow`
when kinds look different.

**Where will it come down?** (`physics/aim2d.h`) `aim2_x_at_y(pos, vel, y)` is where a straight flight crosses height y
(a mark on the ground under a falling bomb); `aim2_arrival(pos, vel, y, min_vy, slack, &t, &x)` also says when, and
refuses what is not coming down (a bot's look at the shots on their way).

**Cover that is chipped away** (`physics/cellwall.h`). Write each wall as rows of text (`#` a cell); `cellwall_begin(&cw,
y, rows, cell_size, gap, hp)`, then `cellwall_add(&cw, centre_x, shape)` for each wall; set `cw.flash_time` and, for walls
that grow back, `cw.regen_time`. Shots: `cellwall_hit_box(&cw, centre, size, damage, from_below)`; something passing
through: `cellwall_erase_box`; a blast: `cellwall_erase_circle`; a laser stops at `cellwall_top_at`. Call
`cellwall_update` each tick, turn `cw.broken[0 .. broken_count)` into debris and set `broken_count` to 0. Draw the cells
yourself (`cellwall_cell`, `cellwall_alive_at` to put a rim only where a neighbour is gone). Sliding walls:
`cellwall_shift(&cw, change)`.

**A sky of stars streaming past** (`render/starfield.h`). `starfield_style_default(&style, vec2(GAME_WIDTH,
GAME_HEIGHT))`, change the layers or colours you want, and keep a `StarfieldView` (travel, sway, speed, time, tint) from
your own state. Draw `starfield_draw_stars`, `starfield_draw_shooting_stars`, `starfield_draw_comets` and
`starfield_draw_dust` with `art_dot(art)`, putting your planets or nebulas between them. Speed above
`style.streak_from` stretches the stars: a warp.

**A video loop** (`render/atlas_clip.h`). Pack the clip's frames into one image (a grid, frame 0 top-left) listed as a
`GAME_ART_STREAMED` line, with a text file beside it: `cols rows frames fps frame_w frame_h`. Read it once with
`atlas_clip_load(&clip, "assets/video/<name>.txt")` and draw with `atlas_clip_draw(r, art_get(art, ART_<NAME>), &clip,
seconds, loop, centre, w, h, tint)` (multiply `tint.a` by `art_fade_in` first, so it fades in when it streams in).

**A picture for something (a sprite).**
1. Add `GAME_ART(WALKER, "assets/sprites/walker.png")` to `game/art.def`: the id is `ART_WALKER`.
2. Where the thing is drawn: `const Texture *tex = art_get(art, ART_WALKER);` If `tex` is not NULL draw it with
   `renderer_sprite(r, tex, pos, w, h, angle, tint)`; otherwise draw the vector shape, as before. Keep the vector shape: it is what
   shows when the file is missing or the player sets GRAPHICS to VECTOR.
3. Put the PNG at `mygame/assets/sprites/walker.png` and rebuild (the build copies the game's `assets/` folders beside the
   executable). At start-up the log says how many of the listed images were found.

The image should be drawn on pure black: `tools/process_sprite.py IN.png OUT.png --size 256` turns "neon on black" into a sprite
whose transparency is its brightness, trimmed and resized. Record how each image was made (tool, model, prompt, seed) in the game's
own documents. `arena/game/world_draw.c` shows all of this for its enemies and pickups.

**An animated sprite.** Make ONE image with the frames side by side, all the same size. Pick the frame with
`art_strip_frame(time, frames, fps, loop)` and draw it with `art_strip_draw` (the arena's flyer).

**Something drawn smaller inside a camera (scales that nest)** (`render/renderer.h`). To draw an object at its design
size times WORLD_SCALE round its own place, without losing a camera's zoom: `const RendererScale before =
renderer_push_scale(r, pos, WORLD_SCALE);`, draw it in design units, then `renderer_pop_scale(r, before);`. The push
multiplies into the scale in force (between `camera_begin` and `camera_end`: the zoom) and the pop puts back exactly
what was there, so what is drawn after it is still zoomed. Pushes nest like brackets. `renderer_set_scale` and
`renderer_reset_scale` REPLACE the scale (the camera's own two calls): never use them inside a camera. `particles_draw`
and the 2D shots draw this way. The lab PARTICLES shows it, and what the old way did (ALT).
**Turned shapes that collide by their shape** (`physics/poly2d.h`). Keep a body's place and turn in the World, not its
corners: each tick build its `Poly2` (a small value on the stack) with `poly2_rect(&p, pos, angle, half)`,
`poly2_triangle(&p, pos, heading, front, back, half_width)` (the apex is `p.points[0]`) or `poly2_regular(&p, pos,
radius, sides, angle)`, and draw it from the same corners (`neon_poly(r, p.points, p.count, vec2(0, 0), width, c)`), so
what is seen is what collides. A point inside: `poly2_contains`. Two shapes: `if (poly2_overlap(&me, &wall, &push))
pos = vec2_add(pos, push);` moves `me` out by the least push (opposite: push the other; half each: share it); run the
pushes two or three rounds when a push out of one shape can put it into another. A ball: `poly2_circle(&shape, centre,
radius, &push)` pushes the ball (its opposite pushes the shape). Where it touches: `poly2_points_inside(&a, &b, out,
max)` both ways round. A shot's path of one tick or a line of sight: `poly2_ray(&shape, from, to, &t, &normal)`. The
lab POLY2D (`labs/game/lab_poly2d.c`) has all of it; the vector pieces (`vec2_dot`, `vec2_cross`, `vec2_perp`,
`vec2_rotate`, `vec2_normalise`) are in `core/math.h`.

**A plane seen from inside it: a one-line view** (`render/eyeview.h`). For an eye that lies in the plane (a raycaster's
one-line view, a sonar strip, a stealth game's sight lines, a Flatland): keep the things it can see as a fixed array of
`EyeShape` (a `Poly2` and a brightness: build its `poly` with `poly2_regular`, `poly2_turned` or the other `poly2_`
builders, the shapes that collide; a slot with fewer than 3 corners is skipped). Each frame fill an `EyeViewEye` (place, facing, field of view, columns) and an
`EyeViewFog` (`clear`, `sight`; or NULL for clear air) and call `eyeview_cast(&eye, shapes, count, &fog, cols, max)`:
one `EyeColumn` per direction, the nearest shape's index, its distance and its brightness after the fog. Draw it with
`eyeview_draw_strip(r, &strip, &eye, cols, n, colors, color_count)`, `strip` from `eyeview_strip_default(x0, x1, y,
half)` (raise `strip.contrast` to deepen the shading), over a panel of your own. A bot or the rules read a shape out of
the same columns with `eyeview_profile`: its run of columns, its nearest point and its `sharpness` (depth gained per
unit of width away from the nearest point: about 1.7 for a triangle seen point-first, 0 for a face seen square-on). The
cast is pure (no drawing, no allocation), so it may run inside the World. With y down the screen, column 0 is the eye's
left. The EYEVIEW lab (`labs/game/lab_eyeview.c`) shows it all.

**Darkness, fog and lights** (`render/fog2d.h`). A dark room lit by a lantern, a maze in fog. Keep the lights as an
array of `Fog2dLight` (where it is, a `clear` radius fully lit, a `sight` radius beyond which it gives nothing, a
`strength` to flicker or fade it); fill a `Fog2d` from `fog2d_default()` (its `floor`: what is seen where no light
reaches; `dark`: the darkness's colour; `cell`: the grid's size). Inside `camera_begin` / `camera_end`, draw the world
that only the lights show (floors, walls), then `fog2d_draw_darkness(r, &fog, lights, count, view_min, view_max)` with
the view from `camera_view`, then the things that shine by themselves, each colour through
`fog2d_fade(color, fog2d_light(&fog, lights, count, pos))` (skip one whose light is about 0: it is lost in the dark).
Overlapping lights take the brightest, never the sum, and the overlay is one grid for all of them, within a vertex
budget (`max_vertices`) at any zoom. The lab `fog2d` (`labs/game/lab_fog2d.c`) shows it.

**A map of the tile map in a HUD corner** (`ui/tilemap_minimap.h`). Each frame make a `TilemapMinimap` for a rectangle
of the screen: `tilemap_minimap_fit(&map, lo, hi)` shows the whole map, `tilemap_minimap_follow(lo, hi, scale, player)`
a window centred on the player. Then, in the order you want them: `tilemap_minimap_back`, `tilemap_minimap_cells` (the
cells a query of yours says yes to, filled: the explored floor, the room the player is in), `tilemap_draw_minimap` (the
walls, one bar a run of wall cells that touch floor; a `TilemapMinimapStyle` with an optional `known` query draws
unexplored walls dim, or not at all), `tilemap_minimap_view` (the camera's view, from `camera_view`),
`tilemap_minimap_blips` (a local array of `TilemapBlip`: squares or diamonds; `edge = true` holds one at the rim as an
arrow while it is off the map: an objective), `tilemap_minimap_heading` (the player's arrow) and
`tilemap_minimap_frame`. Nothing is drawn outside the rectangle. Keep the "known" mask yourself (a byte a cell in the
World, set as the player sees cells). The lab `tilemap_minimap` (`labs/game/lab_tilemap_minimap.c`) puts it together.

**Places joined by doors, with a fade between** (`systems/places2d.h`). For a world of more than one map: the rooms of a
house, the streets of a town. Fill a `Places2` once (`places2_init`, then `places2_add_place(&ps, lo, hi, map)` for each
place, or `places2_add_place_map(&ps, &tilemap, map)` for one made of a Tilemap's cells; `map` is your own index into
your own array of maps), then the doors: `places2_add_door(&ps, place, lo, hi, to, arrive, facing, key)`, a rectangle
in one place leading to a point in another, `key` 0 for an open door or a key number of yours (a `Keys2` set holds the
keys a body carries: `keys2_with`, `keys2_has`). Keep a `Travel2` for the player (`travel2_start(&tr, first_place,
NULL)`: the engine's times, 0.25 s out, 0.1 s black, 0.3 s in) and each tick hand it the body's box: `travel2_tick(&tr,
&ps, lo, hi, keys, dt)` returns one step, `TRAVEL2_LOCKED` (a locked door walked up to, once a visit: a thud),
`TRAVEL2_LEAVING` (the fade out starts), `TRAVEL2_ARRIVED` (the place is swapped: put the body at the door's `arrive`
and turn it to `facing`) or `TRAVEL2_SETTLED`. Stop the body's moves while `travel2_frozen`; draw the place `tr.place`,
then `places2_draw_fade(r, travel2_fade(&tr, alpha), (Color){ 0, 0, 0, 1 })` over it, under the HUD. An arrival point
may be inside the door back: that door is disarmed until the body steps out of it, so it never bounces straight back.
For transitions of your own, `places2_check` alone answers "which door does this box touch". The DOORS2D lab
(`labs/game/lab_doors2d.c`) has three rooms, a locked door and its key.

**People who keep a day; a bot that walks to the goal** (`systems/people2d.h`). Keep a `People2d` in the World
(`people2d_init(&w->people, day_length)`), add each person with `people2d_add` (a `People2dConfig` from
`people2d_config_default(cell)`: the body, the speed, the turn rate, how long to wait before trying a shut way again) and
give each a schedule with `people2d_set_schedule`: up to eight `People2dStop`s, each a place (a cell's middle: mark it
with a letter in the map's text and `tilemap_find` it), an `arrive_by` time of day or `PEOPLE2D_ANY_TIME` and a `stay`, a
facing and a bark id. Each tick call `people2d_tick(&w->people, &w->map, time_of_day, dt)` with the game's own clock (fast,
paused or jumped: a person late for a stop sets off at once), then read `w->people.events` once (the events since the tick before, an order's SET_OFF or BLOCKED among them): `PEOPLE2D_EV_ARRIVED` carries
the stop's bark (turn the id into words and show them, `ui/speech.h`), `PEOPLE2D_EV_BLOCKED` and `PEOPLE2D_EV_GAVE_UP`
say a way was shut (a door the player locked). People plan their own paths round the walls and turn at a capped rate;
draw each at `people2d_pos_at` / `people2d_heading_at` between ticks. A script's "walk hex market" is
`people2d_go_now(&w->people, hex, &w->map, market, true, facing, bark)`; its "wait for hex" is `people2d_arrived`; when the
scene is over, `people2d_resume` hands him back to his day. A demo bot walks the player to the next goal with
`people2d_steer_to(&steer, &w->map, player_pos, goal)`, a move input (-1..1 x and y) given to the player as WASD would
be: a flow field from the goal, followed to the farthest cell the body reaches in a straight line. The lab PEOPLE2D
(`labs/game/lab_people2d.c`) is a town of six people on a fast clock, and a diamond walked to its goal while FIRE is held.
