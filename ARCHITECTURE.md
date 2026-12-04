# Architecture

How the code is laid out and how a game plugs into the engine. [docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md) is the step-by-step
guide to starting a game (its chapters are in `docs/guide/`); [docs/reference/](docs/reference/README.md) lists every public
header, one page a layer; [PLAN.md](PLAN.md) has the milestones; [docs/IMPORT.md](docs/IMPORT.md) says where the code came from.

## Diagrams
Pictures of this page, in Mermaid (shown as diagrams on GitLab and GitHub, plain text to read anywhere):
[docs/diagrams/](docs/diagrams/README.md) has [the layers](docs/diagrams/layers.md), [the parts](docs/diagrams/parts.md),
[a game and the engine](docs/diagrams/contract.md), [one tick](docs/diagrams/tick.md), [one frame](docs/diagrams/frame.md),
[the drawing paths](docs/diagrams/drawing-paths.md) and [making a new game](docs/diagrams/new-game.md).

## Two parts
| Part | Where | What |
|---|---|---|
| **The engine** | `src/`, `tools/`, `tests/`, `assets/shaders/`, `assets/fonts/`, `assets/styles/` | Everything the games share. It names no game, and the words its screens print come from the game: a test (`engine.words`, `tools/check_words.py`) keeps game words out of its strings. Its nouns for a stage and for what the player chooses default to WAVE and CRAFT; a game replaces them (`core/words.h`). |
| **A game** | its own folder; here `sample/`, `arena/`, `rooms/`, `orbit/`, and `labs/` (no game: one small world per engine feature) | Its rules, drawing, lists, data and tests. |

For a game, the engine is **compiled together with that game**. The game supplies its lists as header files that the engine
includes, so a game links "the engine built for this game". CMake's `PERDIA_GAMES` lists the game folders to build (default
`sample` and `labs`; the gate, `tools/check_games.sh`, builds every example and the starter); each gets its own copy of the engine (`perdia_core_<id>`), its executable and tests, and everything it needs at
run time in `<build>/<id>/`. Only the engine files that see a game are compiled again for each (decided 2026-12-01): the
rest, 111 of the 164 source files, include no game header, directly or through another engine header, and are compiled once into
the object library `perdia_shared`, whose objects every game's library takes in. `tools/engine_split.py` sorts the files
when CMake configures; the shared library's include path holds `src/` alone, so a shared file that comes to include a
game header fails to compile there until the next configure moves it. Another game is added with `-DPERDIA_GAMES="sample;/path/to/mygame"`.

**The library and its hosts** (engine 0.52). The same game-free objects are also an archive, the library `perdia`
(`src/` and SDL3 public): the renderer and its layers, both fonts, the interface's pieces, `render3d`,
physics and the job queue. A **host** is a program that links it and no game (none ships in this repository; `tests/test_host.c` is the proof that one needs no game):
`perdia_add_host(<target> SOURCES ... [FOLDER] [INCLUDES] [SHADERS])` builds one into `<build>/<FOLDER>/`. Its
runtime is `core/host.h` (the window and the GPU, opened the way the App opens its own; a fixed-step loop with
update and draw callbacks; raw per-tick input, `HostInput`; unattended runs, a snapshot, and a recorder on a fixed
clock). A host cannot read a game's lists, its tuning or its actions, so nothing in the library does. The three
layers of [PLAN.md](PLAN.md) are this split seen from above: the runtime and the generators are the library, and a
game, a viewer and a headless tool are hosts of it.

| Game | What it is |
|---|---|
| `sample/` | The template: a ship, drifting pods, waves, lives, a combo. It uses every part of the contract, so it stays as it is. |
| `arena/` | **Side view with gravity, scrolling.** An armoured figure (limbs that bend at the knee and the elbow) walks, jumps and fires through a world generated as he goes: hills, plateaus, pools, bridges, crates to break, platforms. Behind it, vectors only: a sky, a planet, three ridges of far hills in parallax, trees, bushes, rocks and grass placed by a hash of where they stand (`game/scenery.c`). The camera follows; the mouse aims; walkers and flyers come in waves; pickups give timed weapons. The game being built on the engine. |
| `orbit/` | **3D, every way up.** A fighter flies with yaw, pitch and roll (mouse-look, a camera that rolls with it) round a ring station in orbit round a gas giant. Raiders hunt it and lead their shots; bombers dive at the ring and seed a swarm that spreads over the hull, a torus whose grid wraps both ways; mines arm when it comes near; rocks tumble and break. Shooting the swarm off, or flying power cells from broken rocks through the dock in the station's hub, cleans the hull. A weapon rack, a target lock with a lead ring, a radar, the station's radio; walls clipped at the camera when it flies into the dock. The engine's 3D example. |
| `rooms/` | **Top-down.** CLASSIC: three hand-made rooms, one screen each. ENDLESS and DAILY: a generated map of rooms and corridors several screens big, a camera, chests to open, one of them locked with a key to find, carry and use; the hero says what he finds. Crawlers find the way round the walls; the mouse turns the hero, a click walks him there, the right button fires. |
| `labs/` | **No game: the engine's test bench.** One program, `perdia_labs`, of many small labs, one per engine feature, each a world of its own to see, play and test that feature alone: Tab goes to the next, L opens a list. A lab is two files of its own and one line in each of three lists (`game/labs.def`, `game/lab_headers.h`, `game.cmake`); `labs.labs` starts, plays (with the lab's bot), replays and draws every lab in the list. A lab that makes GPU objects of its own registers a release with `lab_gpu_on_release` (`game/lab_gpu.h`), called from the labs' `GAME_GPU_SHUTDOWN`. Every new engine feature comes with its lab (decided 2026-12-01); the recipe: [docs/guide/09-engine-work.md](docs/guide/09-engine-work.md#an-engine-features-lab). |

`sample/` is the **fixed shooter** of the four, `arena/` the side view, `rooms/` the top-down one and `orbit/` the one in 3D that flies. Together they cover the kinds of arcade game the engine is meant for.

## The engine's layers (`src/`)
| Folder | Job |
|---|---|
| `render` | SDL_GPU renderer, post-effects (bloom, CRT), shaders, textures, the GPU ledger (`gpu_ledger.h`: every GPU object made and released through `gpu_create_...` / `gpu_release_...`, counted by kind and tag, alive, peak, made in the last frame; the leak check at shutdown), the vector font, neon lines and circles of straight pieces (`neon.h`: `neon_ring`, `neon_ngon`, `neon_arc`, `neon_dome`, each keeping the angle sums of the game it came from), the particle pool; `shake.h`: screen shake from "trauma" (`Shake`: knocks add it, each tick fades it, `shake_offset` gives the offset for `camera_begin` or `renderer_set_offset`; two wobbles and an optional floor as style fields, the cap passed in); `color.h`: `color_lerp`; `backdrop_lights.h`: the menus' drifting motes, fireflies and spores, pure functions of the clock, drawn from a style a game fills; `art.h`: a game's images by id, with animation strips; `camera.h`: a view onto a world bigger than the screen (follow, clamp, zoom, world to screen and back); `shape.h`: pictures made of lines, boxes and rings; `parallax.h`: ridges of far hills from a seed that slide slower than the world, and the repeatable hash for scattering looks-only things; `starfield.h`: a flat sky of star layers streaming past with twinkle, warp streaks, shooting stars, comets and dust, all from hashes (a style and a view the game owns); `atlas_clip.h`: a video clip played from one atlas of frames (its grid file, the frame for a time, half-texel cell coordinates, a crossfade between frames); `fog2d.h`: darkness over a flat world with holes round lights (`fog2d_light`: how lit a point is from a clear and a sight radius per light, the brightest light winning; `fog2d_draw_darkness`: one grid of gradient quads over the view, split at the holes' edges, within a vertex budget, in world units through a camera); `eyeview.h`: a plane seen from inside it, 2D projected to 1D (a ray per column against polygons, the nearest hit dimmed by a fog, the profile a bot reads, the line drawn as a band of light); textured triangles and the atlas mode (`renderer.h`) for pictures on 3D surfaces; `renderer_collect.c`: the renderer's collecting mode for headless tests (`renderer_begin_collect`: vertices and runs go into a caller-owned array, no GPU) and the helpers that inspect a batch (bounds, run sizes, run textures, a GPU-free test texture); `vecfont.h`: the vector font's glyphs, every printable ASCII character in a display face (the engine's look) and a proportional reading face, measuring and wrapping into caller-owned spans, pure (`font.h` draws them); `renderer_scale.c`: the offset and the scale every point goes through, scales that nest (`renderer_push_scale` / `renderer_pop_scale`: something drawn at WORLD_SCALE inside a camera's zoom keeps the zoom); `layer.h`: the layers of a frame (the scene, the interface over the finished picture, a second interface layer for a recording), the kinds of run (plain, distance field, corner, edge), round rectangles and capsules, and which layers the window and a captured frame take; `renderer_patch.h`: shapes already in the batch rewritten or moved (a panel's background sized after its rows); `sdffont.h`: the real font, Inter, drawn from a distance-field atlas baked at build time (measuring, layout and wrapping pure; the renderer's own copy made on first use); `font.h` also draws STYLED vector text (`FontStyle`: weight, slant, a gradient, a shadow, glow, spacing, round stroke ends), and `vecfont.h` has a third face, `VECFONT_ROUND`, with true curves; `uiview.h` (with `uiview2d.h`): the interface's seam to whichever renderer drew the world. "The frame, its layers and the interface" below |
| `render3d` | 3D views drawn through the 2D renderer: `math3d.h` (Vec3), `view3d.h` (a camera with yaw and pitch, perspective or orthographic (`view3_set_ortho`): project, depth, culling), `painter3d.h` (a list of things to draw, sorted far to near, since there is no depth buffer), `mesh3d.h` (3D vector shapes as data, turned, scaled and lit), `billboard.h` (upright pictures facing the camera, `billboard3_draw_roll` through a camera that rolls; like `view3_textured_triangle` and the atlas mode, deprecated for 3D games since 0.32: vector shapes and meshes instead), `particle3d.h` (sparks, glows and smoke in the world, sorted with the scene), `clip3d.h` (near-plane clipping: a segment or triangle cut where it passes the camera, texture coordinates carried through, with `view3_line`, `view3_triangle`, `view3_textured_triangle` and the opt-in `mesh3_draw_clipped`, so a first-person view has no holes), `orient3d.h` (full orientation: a quaternion and a right / up / forward basis with yaw, pitch and roll, and `View3R`, a camera that can roll, beside `View3`; clipping, particles and billboards have `view3r_` / `_roll` forms for it), `mesh3d_oriented.h` (a `Mesh3` turned by a basis through either camera, with optional back-face culling), `shake3d.h` (the screen shake as a move of the camera's eye along its right and up), `fog3d.h` (depth fog: `fog3_linear` with a floor, `fog3_linear_reach` by shares of the reach), `landdraw.h` (a `physics/heightmap.h` land drawn through a `View3`: the visible tiles queued into a `Painter3` at their unwrapped places, one tile drawn in the look a game's callback gives, a shadow and an aim marker laid on the ground), `sky3d.h` (hashed stars all round a `View3R`, an even point on a sphere, dust in boxes round the eye), `chase3d.h` (a camera that eases after a craft with a full orientation, or sits rigid in it, blended between ticks), `dvec3.h` (places in doubles for a world bigger than a float holds: `DVec3`, `dvec3_relative` to the camera, and `DVec3Origin`, a floating origin that rebases past its reach, so the float views only see small numbers), `kepler.h` (bodies on circles and ellipses placed from the clock in doubles, never stepped, so nothing drifts; orbit rings drawn clipped through either camera; gravity wells: the pull inside a radius, the innermost well that holds a point), `sphere3d.h` (lit spheres for any number of planets: a dot, a 2D disc with a terminator, bands and an atmosphere rim, or the close-up in 3D, by how big they look; rings drawn in a half behind and a half in front), `speedfx3d.h` (speed shown: the field of view by speed, eased tick by tick, and a jump tunnel with its spool-up, drawn in the camera's frame), `farscale3d.h` (far bodies drawn nearer with the same size on the screen, and distance keys that sort big spheres right in a `Painter3`); `math3d.h` also turns a direction or a velocity towards a target (`vec3_turn_towards`, `vec3_steer_keep_speed`, `vec3_steer_set_speed`); `pick3d.h` turns the screen back into the world: the pointer's ray (`view3_screen_ray`, for `physics/collide3d.h`'s ray tests), where it meets the ground, the thing projected nearest the pointer (`view3_pick_nearest`); `orbit3d.h` (bodies under one planet's gravity stepped by velocity Verlet, in doubles, with a push held through the tick; a frame locked to an orbit; a planet's shadow with a soft edge; `kepler.h` holds the formulas both share, `kepler_mu_for_period`, `kepler_circular_speed`, `kepler_pull`, and a body goes between the clock and the integrator); `rig3d.h` (camera rigs: first person, third person on a lagging boom, orbit and top, switched with a blend, the eye in doubles); `uiview3d.h` (a `UiView` from a `View3` or `View3R`). Optional: a 2D game never includes them. The batch they all draw into has a fixed size: `renderer_stats` (`render/renderer.h`) says how full a frame is and how much it had to drop |
| `input` | keyboard, gamepad and mouse; actions, rebinding; the engine's fixed actions that no game rebinds (the menu directions, and the two page actions `ACTION_MENU_PAGE_PREV` / `_NEXT`: Page Up / Page Down, a pad's LB / RB, read by the interface's screens as part of the `Input`, so a bot and a replay turn pages); `input_action_keys` / `input_action_buttons`: the names of what an action is bound to now, for a prompt; the mouse's motion per tick and a captured pointer for mouse-look (`GAME_MOUSE_LOOK`, or switched while running by `GAME_MOUSE_LOOK_ON`), the right stick; `pointer_stick.h`: the pointer's place as a joystick (a dead zone, a reach, a curve: -1..1 per axis, steering on a trackpad); game-defined actions and axes; how far a trigger is pulled (`input_amount`); the mouse wheel as bindings and `Input.wheel`; `input_autofire`: an action held for the player (Settings > Accessibility), pressed on the tick it goes down or on every tick; the trackpad: `Input.wheel_x` and `Input.pinch`, bindable as WHEEL LEFT / RIGHT and PINCH OPEN / CLOSE |
| `physics` | world building that knows no game. `ground.h`: land as a height map with gravity, slopes, jumps, water and bridges, in a window that slides along a long world. `landgen.h`: land generated chunk by chunk from a seed. `blocks.h`: solid boxes to make objects from. `tilemap.h`: maps of cells with walls, sliding, line of sight and room for a body to walk straight, that a game can change. `mapgen.h`: rooms and corridors generated from a seed. `flow.h`: the way to a target from every cell, round the walls (a breadth-first search), for a point or a square body that it keeps off a maze's corners. `spread.h`: something spreading from cell to cell (a blight, fire). `aim3d.h`: aiming a falling shot at a moving target, and a target lock. `aim2d.h`: where a straight 2D flight reaches a height. `cellwall.h`: walls of cells with hit points, chipped by box hits, erased by boxes and blasts, growing back, sliding. `shots2d.h`: a fixed pool of 2D shots (first free slot) drawn as streaks, hot streaks or colour-aid arrows. `wrap.h`: a world that wraps round (a torus): a place put back inside, the short way from a to b, the copy nearest a point, in each of the float forms the games use, and for grid cells. `heightmap.h`: a wrapping height map of up to 256 x 256 corners from a seed (fractal noise stretched and shaped, a sea level, a flat home pad and outposts on dry land), with the height under a point, sea, pad and near-pad questions. `scatter.h`: props scattered over a height map by a density noise (not in the sea, on steep ground, by pads or where a game's callback says), into a caller-owned array, and a coarse grid so a hit test looks only at the spots round a point (upright cylinders, wrapping). `collide3d.h`: 3D collision questions (overlap, closest point, ray, swept ball and push-out for balls, axis-aligned boxes, capsules, triangles, level ground and upright cylinders), with no state, no drawing and no allocation. Pure functions of their arguments: the game passes its own numbers. `poly2d.h`: turned convex polygons of up to 8 corners held by value (a turned rectangle, a pointed triangle, a regular polygon), point inside, the corners of one inside another, convex against convex by the separating axis test with the least push-out, a circle's push-out and a segment's entry point and normal (`core/math.h` has the vector pieces: `vec2_dot`, `vec2_cross`, `vec2_perp`, `vec2_rotate`, `vec2_normalise`) |
| `audio` | mixer, WAV and OGG music with a loader thread, the synth, event to sound; the synth's layers (`sfx_internal.h`) may start late (`delay`) and strike each note of a stepped pitch again (`restrike`), and `sfx_render` / `sfx_design_render` make a sound into a caller's buffer without allocating |
| `ui` | menus (keys, gamepad and mouse; a `Menu` placed, aligned and in any of five faces: `x`, `MenuAlign`, `MenuFace`) and toasts; `screen_layout.h`: a screen as a table of parts in drawing order (`ScreenLayout`, `ScreenPart`, `ScreenWords`, a `ScreenContent` of what it shows this frame; shared kinds and a screen's own kinds; `screen_fit_begin` for a drawing shown in another box than it was made for), with `title_layout.h`: the title's default table and three other layouts; `theme.h`: the colours of the screens round the game by role (`UiTheme`, `ui_theme()`), changed by a game's `GAME_UI_THEME`; `hud.h`: nine anchors for putting HUD items on the screen's corners and edges, the large HUD's sizes (`hud_size`, `hud_grow`) and a framed bar for a share (`hud_bar`, `HudBarStyle`, with an optional low blink that respects REDUCE FLASHING); `inventory.h`: things carried and the row of slots that shows them, with a capacity and, optionally, one always in hand to cycle through and use; `speech.h`: a line of words over a character, a name under the pointer; `dialogue.h`: a dialogue box that plays a scene script (typing, pages by the font's wrap, the speaker's name and colour from the game's table, choices, the game's events); `blip.h`: `HudBlip` (a world place, a colour, a size) for `minimap.h` (the whole wrapping world in a HUD corner: a block query, grid corners, world places, blips, a frame) and `radar.h` (centred on a craft in its own axes, blips clamped to the rim with a stalk for height, segments of the world); `reticle.h`: the target-lock sight (brackets closing in, the locked colour and word, the lead ring) for an `Aim3Lock`; `tilemap_minimap.h`: a 2D Tilemap's map in a HUD corner (the whole map or centred on the player, walls as merged runs, an optional known mask dimming what is unexplored, cells lit, the camera's view, blips held at the rim, a heading arrow, all cut off at its rectangle); `cockpit.h`: a canopy frame round a cockpit eye (struts, a bow, the dash, the glass's tint, from a `CockpitStyle`) and dash gauges (a speed tape, a throttle bar, an attitude ball), all leaning and shaking with a `CockpitPose`; `perf_overlay.h`: the performance overlay (F12 or SETTINGS: PERFORMANCE, every build: fps, average and p99 frame, CPU, swapchain and pacer waits, a frame-time graph, the game's own lines); `ui.h`: the interface's pieces (panels at the nine anchors with rows and columns; reading pieces; acting pieces with pointer, keys, pad and focus; one fixed `Ui`, a `UiInput` with two adapters, a `UiStyle` apart from layout and readable from text; labels pinned to the world; a Ui switched to a readout with `ui_set_enabled`); `ui_keys.h`: key prompts named from the bindings (`UiKeyNames`, read in the update, shown by `ui_prompt_action`); `ui_screen.h`: an options and help overlay of tabs and pages; `ui_backdrop.h`: what lies behind a screen, drawn in code |
| `core` | the App and main loop, the event bus, RNG, paths, tuning, snapshots, `heapcount.h` (SDL's allocations counted, installed first in `main`: allocations a frame, blocks alive, RSS, VRAM), `sort.h` (`sort_array`: a heapsort that never allocates), the soak run (`bench_soak.c`: `PERDIA_BENCH_SOAK`, STABLE / GROWING / CHURNING), Debug scenes (also in a Release build configured with `-DPERDIA_MEDIA=ON`: `PERDIA_DEV_SCENES`, `core/app.h`), the benchmark (`bench.h`: `PERDIA_BENCH=1`; CPU or GPU bound from the swapchain wait and frame fences, `PERDIA_BENCH_GPU=1` for the GPU's own ms through `render/renderer_timing.c`, `PERDIA_BENCH_SKIP=bloom` for the bloom's share of the frame); `startup.h`: the command line (`--version`, `--check`) and a plain message, a dialog and an exit code for the step of the start that failed; `math.h` (vectors, boxes, the distance from a point to a segment for fast shots, `vec2_turn_towards` for a homing turn, `smoothstepf`, `approachf`, `ease_share`); `hash.h`: repeatable "random" numbers from whole numbers (the engine's `hash_01`, and the two other hashes the games were built with); `noise.h`: smooth value noise in octaves on a power-of-two grid that wraps; `pacing.h`: the player's frame-rate cap and vsync (the present mode, a deadline timer that does not drift, the frame snapped to whole ticks, nothing drawn while the window is hidden, a lower cap unfocused; off in an unattended run); `noise3d.h`: seeded 3D gradient noise in doubles, plain, fBm and ridged, pure and the same on every machine (for points on a globe; `noise.h` stays the 2D float one); `jobs.h`: a fixed queue of up to 64 jobs run by up to 8 worker threads, one owner thread, no allocation after `jobs_init`, and with 0 workers every job run inside `jobs_add` in order (tests, headless runs); the queue decides no order the world can see; `host.h`: the runtime for a program that is not a game ("The library and its hosts" above) |
| `systems` | save file (with a game's own settings), key-value files, score tables, achievements, stats; `rack.h`: a rack of weapons with ammo and levels; `worldchanges.h`: what the player changed in a world made from a seed (a chunk, a thing's number in it, its new state; sorted, a fixed 4096, forgetting the farthest, the oldest or nothing when full: the arena's broken crates); `lineparse.h`: the pieces of a reader for a game's own text files (lines without comments, words, comma items, whole and decimal numbers, keywords, the first mistake with its line); `run.h`: the run's rules every arcade game repeats (points times the difficulty, rounded; an extra life every N points up to a most; the combo, one more per quick hit or by a table of hits; a slowed or cheated run stays marked), which return what changed so the game emits its own events; `route.h`: routes of waypoints (loops or one-way, a wait at each) followed far away exactly by time and close by as a steered body, handed between the two without a jump, and `RouteLod` picking the near movers by distance with hysteresis and a budget (traffic, patrols, buses); `places2d.h` (2d part): places of their own (rooms, streets: bounds or a Tilemap each) joined by doors, a door's rectangle leading to an arrival point and facing in another place, keys for locked doors, and the trip through a door as a fade out, black and fade in ticked by dt, with the re-arm rule (a door the body arrives standing in is disarmed until it steps out); `script.h`: dialogue, choices and cut-scenes as text (say, choose, flags, if, goto, goal, checkpoint) with a pure runner that hands the game's own verbs back as commands (docs/script_format.md); `people2d.h` (part 2d): people who live in a top-down world, a fixed pool each keeping a schedule of stops (a place, an arrive-by time or a stay, a facing, a bark), walking round a Tilemap's walls on a planned path, turning at a capped rate, falling back when a way is shut (retry, give the stop up), taking a script's order (`people2d_go_now`, `people2d_resume`), events out; and `people2d_steer_to`, the move input that walks a bot's body to a goal through a maze |
| `states` | the screens: title, launch, play, pause, settings, accessibility, controls, achievements, high scores, name entry, demo, how to play, each but play and the demo drawn from a table of parts made when it opens; `screen_tables.h`: every screen's default table (`<screen>_layout_default`), the ids of its lines of words and its own kinds of part; `screen_draw.h` (engine only): what the states share to open and draw a table (`screen_open`, the backdrop and GAME-part callbacks); `launch_lines.h`: the lines of numbers under a craft on the launch screen, built by a pure function (the game's `GAME_LAUNCH_LINES` or the engine's shot stats) |

A layer includes only layers above it in this table, plus the game's contract headers. `core` is two things: its base (`math.h`, `rng`, `hash.h`, `noise`, `config.h`, `paths`, `tuning`, `events`, `startup`, `words.h`) sits under `render`, included by every layer, and the App (`app`, `app_dev.c`, `bench`, `snap`) sits over `states`: it holds the renderer, the input, the audio, the save, the scores and the screen stack, and the screens include it in turn ([the layers diagram](docs/diagrams/layers.md)). Two exceptions: `render3d/landdraw.h` reads `physics/heightmap.h`, the land it draws (`physics` itself uses only `render3d/math3d.h` from `render3d`), and `core/tuning.c` reads its file with `systems/kvfile.h`.

**Worlds larger than floats** (`render3d/dvec3.h`, core part, header only). Places in doubles, an origin chosen each frame (`DVec3Origin`),
everything drawn at `dvec3_relative(place, origin)`: the float views only ever see small numbers. The projected camera (`view3r_`),
`rig3d.h` and `kepler.h` / `orbit3d.h` follow the convention; the DVEC3, KEPLER and ORBIT 3D labs show it.

**Save slots (`systems/slots.h`).** A game's progress in N slots (`SaveSlots`, one file each, `<prefix>_<n>.cfg` in
the save folder), beside `systems/save.h`'s settings: a `SlotData` of named values (flags, counters, choices, by name so
an old slot still reads), the act, scene and checkpoint, the time played, a label and a stamp the caller gives (the
World has no clock). The pure half (`slot_encode` / `slot_decode`, kvfile text; a damaged or newer slot refused whole
and reported) is what a World or a lab may call; the file half (`save_slots_scan` / `_save` / `_load` / `_delete` /
`_continue`, atomic writes, nothing touched in an unattended run) runs from the game's hooks. Test `<id>.slots`; lab
`save_slots`.

**The journal (`systems/journal.h`, `ui/journal_draw.h`):** a logbook of up to 64 entries kept between sessions (a
game-defined category, a key that adds each entry once, title, text, the caller's time stamp, read and done marks),
newest-first lists and unread counts, and a pure round trip through `kvfile` text so a game keeps it in its own save
(the file is the game's). Its panel draws tabs, a scrolling list and the chosen entry's words with `render/font.h`.
Both core. Lab: JOURNAL; test `<id>.journal`.

## The frame, its layers and the interface
What a person reads and acts through, in a game, a viewer or a world: one set of pieces over any of the renderers
(designed 2026-12-02, [PLAN.md](PLAN.md) "The interface"; the recipes are in
[docs/guide/05-screens-and-hud.md](docs/guide/05-screens-and-hud.md)).

**The frame's order** (`render/layer.h`). Every drawing call goes into the one 2D batch, and every run of the batch
remembers a LAYER. `renderer_end_frame` draws them in this order, whatever the order of the calls:

| Step | What | Where it is drawn |
|---|---|---|
| 1 | The SCENE (`RENDER_LAYER_SCENE`): the 2D batch as before, with the 3D passes' picture in it | the HDR target, 4x MSAA, at the scene's size (1080p, or the window's own pixels with RENDER NATIVE) |
| 2 | The post-effects: bloom, tone mapping, the CRT filter (`render/postfx.h`) | out to the window |
| 3 | The working interface (`RENDER_LAYER_UI`) | over the finished picture, at the window's own pixels, one sample a pixel |
| 4 | The interface made for showing (`RENDER_LAYER_SHOW`) | the same, over that |

`renderer_set_layer` says which layer the calls that FOLLOW go to (it returns the one in force, to put back);
`renderer_begin_frame` resets it to the scene, so code that never names a layer draws as it always did, and an arcade
HUD blooms with the world. The interface's layers are not bloomed or graded and stay sharp when the scene is drawn
smaller than the window. A run also has a KIND, drawn by `ui.frag`: PLAIN (texture times colour), DISTANCE (the
texture is a distance field: the real font), CORNER (quarter circles with a one-pixel rim: `renderer_round_rect`,
`renderer_capsule`) and EDGE (a line's soft rim in an interface layer, set by `renderer_line` itself, since there is
no MSAA over the window). The window shows both interface layers (`renderer_set_window_layers`). A CAPTURED frame
(`core/snap.h`, the host's recorder; `render/renderer_capture.c`) takes the scene alone unless
`renderer_set_capture_layers` adds layers: `PERDIA_SNAP_HUD=none|show|ui|all` for a game, `HostDesc.capture_layers` for
a host. Only the interface's layers can be left out; what is drawn in the scene is part
of the picture. A collecting renderer records layers and kinds the same way (`renderer_run_layer`,
`renderer_run_kind`, `renderer_layer_vertices`).

**Two kinds of font.** The VECTOR font (`render/vecfont.h`, drawn by `render/font.h`) is strokes on a grid: no
files, sharp at any size, bloomed in the scene; every screen of the engine uses it. It has three faces, each with
every printable ASCII character: `VECFONT_DISPLAY` (the engine's look, one width), `VECFONT_READING` (finer,
proportional, for longer text) and `VECFONT_ROUND` (proportional with true curves on quarter units; its table,
`render/vecfont_glyphs_round.c`, is written by `tools/vecfont_round.py`, never by hand). A `FontStyle` gives any face
weight, slant, a gradient, a shadow, glow, spacing and round stroke ends (`font_draw_styled`). The REAL font
(`render/sdffont.h`) is Inter, Regular and SemiBold (SIL OFL 1.1, `assets/fonts/`: the one exception to "no art files
in this repository"), for interfaces that are read rather than glanced at: ASCII and Latin-1 from UTF-8, kerned,
with tabular digits. The build's host tool `perdia_bake_font` (`tools/bake_font.c`, stb_truetype) turns each file into
a distance-field atlas, a glyph table, kerning pairs and line measures as constant C data
(`<build>/sdffont/sdffont_baked_<name>.c`), compiled into `perdia_shared`: no font file is opened at run time, and
one atlas is sharp from 12 units to 96, at 1080p and 4K. Every `Renderer` carries the two atlases, made the first
time `sdffont_draw` asks (about 3.5 MB), so a game that only uses the vector font never pays for them. Both fonts
take the same place, size (the capitals' height) and alignment, and both draw in any layer.

**The pieces** (`ui/ui.h`). Immediate mode: a piece is a function call that finds its place in the open panel, draws
itself and returns what the person did to it this tick. No tree of widgets is kept; the only state is one fixed `Ui`
(the focus, the pointer, the panels' heights from the pass before), owned by the host or the game. Four things are
kept apart:

| Part | What it is | Files (`src/ui/`) |
|---|---|---|
| `UiInput` | one tick's input as the pieces read it: a pointer and its button, confirm, back, directions, adjust, the wheel, tab | `ui_input_host.c` (from a `HostInput`), `ui_input_actions.c` (from a game's `Input`) |
| `UiStyle` | the face of the words (the vector font's three faces, the real font's two weights), sizes, colours by role (`UiRole` names one for words a caller places: `ui_note`, `ui_text_at`), a panel's shape and opacity, in the scene or after it; `ui_style_neon` and `ui_style_clean`; lines of `name = value` read by `ui_style_parse` / `ui_style_load` and written by `ui_style_write` (three shipped: `assets/styles/neon.style`, `clean.style` and `round.style`, the round vector face on dark panels) | `ui_style.c`, `ui_style_file.c` |
| Layout | units of the 1920 x 1080 picture; a panel at one of the nine anchors of `ui/hud.h` or at a point, rows stacked downward, `ui_row` columns; a panel's background sized after its rows in the same pass (`render/renderer_patch.h`); a panel's height remembered from the pass before by its id (its title), so a panel that comes and goes does not move another's pointer boxes | `ui_layout.c` |
| Pieces | reading (heading, label, note, value, bar, prompt, a prompt whose key is named from the bindings, paragraph, free text, a pin on the world whose label keeps clear of earlier pins and panels) and acting (button, toggle, slider, stepper, a choice of a few on one row, list, a pin that can be chosen), with hot, active and focus, the menus' parked-pointer rule, and every piece reached without a pointer; a Ui that is shown but not live (`ui_set_enabled(ui, false)`) draws its acting pieces as their values and takes no input | `ui_pieces.c`, `ui_act.c`, `ui_text.c`, `ui_pin.c`, `ui.c`; per game: `ui_keys.c` |

The same pieces are called in two passes: a TICK's pass in the update (`ui_begin(ui, NULL, &input, dt)`: they act,
nothing is drawn) and a FRAME's pass in the draw (`ui_begin(ui, r, NULL, 0)`: they draw, nothing is acted on). So a
tick's input is acted on exactly once whatever the frame rate, and every result is applied in the update, in tick
order: a world with an interface still replays. An acting piece reads its value through the pointer it is handed in
both passes and writes it only in a tick's pass, on the tick the person changed it; a frame's pass never writes, so
a draw handed its world as `const` gives the pieces locals to point at (`ui/ui.h`, "STATE THE DRAW MUST NOT
WRITE"). `ui/ui_screen.h` builds an options and help overlay from the pieces
(a `UiScreen` of state with no pointers, a `UiScreenDesc` of borrowed tables, pages that are the caller's
functions); `ui/ui_backdrop.h` draws what lies behind it (a gradient, stars, a grid, a nebula, or a veil over the
live world), each a pure function of a time and a seed within a vertex budget.

**What a host and a game each use.** Everything above is in the library `perdia` and depends on no game, so a
host links it, with two exceptions that read a game's actions (`input/input.h`) and are compiled per game:
`ui_input_actions.c` and `ui_keys.c`. A host fills its `UiInput` with `ui_input_from_host` (keys and pointer; a
`HostInput` carries no gamepad); a game with `ui_input_from_actions` (the menu directions, confirm and back as the
engine's menus read them, so a pad drives every piece; `tab` from the Input's two fixed page actions,
`ACTION_MENU_PAGE_PREV` / `_NEXT`, so a recorded `Input` turns a screen's pages too). The arcade pieces are separate
and unchanged: `ui/hud.h`, the radar, minimap, reticle, cockpit, inventory, speech and toast. A game may use both in
one frame; a host can use only the pieces. The labs UI and UI
SCREEN are the worked examples.

**The screens round a game are tables of parts** (`ui/screen_layout.h`, `ui/title_layout.h`,
`states/screen_tables.h`, `states/screen_draw.h`; decided 2026-12-02). The title, launch, pause, settings,
accessibility, controls, how to play, high scores, achievements and name entry (`states/`, per-game engine files
that read a game's lists) are not made of the pieces: each is drawn from a `ScreenLayout`, a fixed array of at most
16 `ScreenPart`s in drawing order. A part has a kind, an anchor and offset, a size, an alignment and a
`ScreenWords` (one of five faces, a colour by `UiTheme` role or its own, an opacity, a `FontStyle`, the scene or an
interface layer). The shared kinds are BACKDROP (the game's, none, or a `UiBackdrop` the part carries), VEIL, PANEL,
HEADING, RULE, SWEEP, TEXT, MENU, HINT and GAME; what only one screen has (the score table, the key columns, the
how-to rows, the letters, the craft, the achievements list) is a part of that screen's own kind, numbered from
`SCREEN_PART_OWN` and drawn by its state inside the part's box (`screen_fit_begin` scales and moves a drawing made
for the default box). The table is apart from the content: a state fills a `ScreenContent` on the stack each frame
(the heading, the lines of words, the `Menu` and its rows, the clock, three callbacks) and calls
`screen_layout_draw`. The flow, the same for every screen:

1. The state's `enter` calls `screen_open`, which calls `app_screen_layout` (`core/app_front.c`, the one place that
   knows every default): the default table is made from the tuning, then the game's `GAME_SCREEN_LAYOUT(screen,
   layout)` changes it. A screen worked through its menu that comes back with no MENU part is given its default
   again.
2. The `Menu` is placed from the MENU part (`screen_layout_place_menu`: x, alignment, face, row height, the
   pointer's area), at `enter` and each tick, so the pointer's rows are where the rows are drawn.
3. The draw hands every part to `screen_layout_draw`; a GAME part goes to the game's `GAME_SCREEN_DRAW`, an own part
   to the state's `draw_own`.

`ui/screen_layout.h` and `title_layout.h` know no App, game or tuning, so a lab or a test makes and draws a table by
hand. A game naming neither hook has every screen as it was before there were tables, vertex for vertex: each
screen's old drawing is kept in its test as a reference and compared bit for bit ("Tests"). PerDia Orbit's title,
pause menu and settings (`orbit/game/title.c`) and the labs TITLE LAYOUT and SCREEN LAYOUT are the worked examples;
the recipe is in [docs/guide/05-screens-and-hud.md](docs/guide/05-screens-and-hud.md).

**UiView: the seam to the ways of drawing a world** (`render/uiview.h`). The renderers stay separate (the 2D
batch through a `Camera`, a projected view) with no single call over them; what is common is one
small struct of plain data, a `UiView` (an eye in doubles, three directions, a scale, a kind: perspective, ortho,
flat or strip), filled once a frame by whichever renderer drew the world. It answers "where on the screen is this
world point" (`ui_view_project`), "what ray lies under this screen point" (`ui_view_ray`) and "which of these points
is under the pointer" (`ui_view_pick_nearest`). Pins and picking go through it, so the interface never asks which
renderer is in use. The fillers follow the parts, which is why they are three files:

| Filler | From | Part |
|---|---|---|
| `render/uiview.h`: `ui_view_perspective`, `_ortho`, `_flat`, `_strip` | the caller's own numbers | core |
| `render/uiview2d.h`: `ui_view_from_camera`, `ui_view_from_eyeview` | a `Camera`, the eye-view's line | 2d |
| `render3d/uiview3d.h`: `ui_view_from_view3`, `_view3r` (and `_at`) | a `View3`, a `View3R` | 3d |

The `_at` forms are for a world drawn relative to an origin in doubles; `render3d/dvec3.h` is in the core part for
this (header only).

**Camera rigs** (`render3d/rig3d.h`, 3d part). Views of a world are not interface: a `Rig3` places a camera by one
of four rules (first person, third person on a boom whose swing lags as a critically damped spring, orbit, top)
from a subject and the look controls, switches between them with a blend (`rig3_set_kind`), and gives the eye in
doubles and a basis blended between ticks, for a `View3R`. `rig3_fit(rig, radius)` sizes
every length of a rig (the boom, the orbit's and the top view's distances and their limits) for the ball its
subject fits in, so one rig suits a walker and a station. Deterministic and free of padding, so it may live in a
replayed World. `render3d/chase3d.h` stays for a craft the camera rolls with.

Labs: LAYERS, SDF FONT, VECFONT, UI, UI SCREEN, RIG 3D, TITLE LAYOUT, SCREEN LAYOUT. Tests: `<id>.layer`,
`.sdffont`, `.vecfont`, `.ui`, `.ui_live`, `.ui_screen`, `.ui_backdrop`, `.uiview`, `.rig3d`, `.screen_parts`, for
every game `.title`, `.screens_menus` and `.screens_pages`, `labs.labs_interface`, and `engine.bake_font`.

## Parts
The layers say what a file does; the **parts** say which kind of game needs it. Each part is a source list in
`CMakeLists.txt` (`PERDIA_ENGINE_PART_CORE`, `_2D`, `_3D`), not a folder: a header keeps its path whatever its part.
Every game is compiled with all three (`PERDIA_ENGINE_SOURCES` is their union; the linker leaves out what a game never
calls). A part includes only the headers of the parts it needs: `engine.parts` (`tools/check_parts.py`) reads the lists and
every `#include` in `src/`, fails on a file in no list or in two, and on an include across the lines, unless the pair is
one of its written exceptions, each with its reason. `tools/check_parts.py --list` prints each header's part
(`core/app.h core`), one per line.

| Part | Folders and files | Needs | Who needs it | Starter kind |
|---|---|---|---|---|
| **core** | `core/`, `input/`, `audio/`, `states/`, `main.c`; `systems/` kvfile, save, rack, run, achievements, stats, scores, lineparse, route, slots, script, journal, worldchanges; `ui/` menu, toast, theme, hud, inventory, speech, dialogue, front_menu, screen_layout (and screen_layout_draw), title_layout, journal_draw, perf_overlay, ui (the interface's pieces: and ui_layout, ui_style, ui_style_file, ui_pieces, ui_act, ui_text, ui_pin, ui_input_host, ui_input_actions, ui_internal.h), ui_keys (key prompts named from the bindings), ui_screen, ui_backdrop; `render/` shader, texture, renderer (and renderer_collect, renderer_scale, renderer_timing, renderer_capture), layer, renderer_patch, postfx, gpu_ledger, gpu_staging, neon, font, art, shake, backdrop_lights, particle, color.h, vecfont (and vecfont_glyphs, vecfont_glyphs_round), sdffont (and sdffont_gpu, sdffont_wrap, sdffont_baked.h; the two baked faces are made by the build); `physics/wrap.h`, `render3d/math3d.h` (the `Vec3` maths: header only, needing only `core/math.h`, and `wrap.h`'s two `Vec3` forms use it), `render3d/dvec3.h` (places in doubles: header only), `render/uiview` (the interface's seam to whichever renderer drew the world: `UiView`, `ui_view_project`, `ui_view_ray`, `ui_view_pick_nearest`; it holds its eye as a `DVec3`) | nothing | every game | all three |
| **2d** | `physics/` ground, landgen, blocks, tilemap, flow, mapgen, spread, cellwall, shots2d, aim2d.h, poly2d; `render/` camera, shape, parallax, starfield, atlas_clip, eyeview, fog2d, uiview2d (a `UiView` from a `Camera` or an eye-view); `ui/` tilemap_minimap; `systems/` places2d; `systems/` people2d | core | side views, top-down rooms, fixed shooters (`sample`, `arena`, `rooms`) | 2d: core + 2d |
| **3d** | `render3d/` view3d, painter3d, mesh3d, billboard, clip3d, particle3d, orient3d, mesh3d_oriented, sky3d, chase3d, landdraw, farscale3d, fog3d.h, shake3d.h, kepler, orbit3d, sphere3d, pick3d, speedfx3d, uiview3d (a `UiView` from a `View3` or `View3R`), rig3d (camera rigs: first person, third person, orbit and top, blended); `physics/` aim3d, collide3d, heightmap, scatter; `ui/` minimap, radar, reticle, blip.h, cockpit | core | any game drawn in perspective (`orbit`) | projected: core + 3d |

No include crosses the lines: the list of written exceptions in `tools/check_parts.py` is empty since 2026-11-29
(TD-026), and stays so (a new crossing is cured by moving the function).
The two it held were cured so: `render3d/math3d.h` is in core's list (the part is the list's, not the folder's), so
`physics/wrap.h` (core) includes core; `render3d/sky3d.c` scatters its stars by `core/hash.h`'s `hash_01` (the same
numbers `render/parallax.h`'s `parallax_hash01` gives, so the sky is unchanged). (The landdraw exception of the layers
above is no exception here: `landdraw` and `heightmap` are both in 3d.)

## A game's folder
```
sample/
  game.cmake          its id, its executable's name, its source list, its tests (and helpers they share: PERDIA_GAME_TEST_SOURCES), the engine version it needs; optionally its own shaders (PERDIA_GAME_SHADERS) and PERDIA_GAME_TIDY_TESTS (clang-tidy reads its tests)
  game/               its code and its manifest (below)
  data/tuning.cfg     every tuned number (baked into the build)
  data/...            optionally text files baked into the program as C arrays (PERDIA_GAME_BAKE_TEXT in game.cmake: perdia_bake_text, tools/bake_text.cmake; #include "baked/<C name>.h")
  data/achievements.txt
  assets/             sprites, backgrounds, music, sfx (optional: the example games ship none and draw vectors)
  tests/              its own tests (they link the engine's tests/test_common.c)
```

## The contract: what a game must supply
**Manifest (lists the engine includes, "X-macros"):**
| File | Gives the engine |
|---|---|
| `game/game_info.h` | the game's name, window title and save folder |
| `game/tuning_list.h` | the name, range and meaning of every one of the game's tuned numbers (the engine's own are in `core/tuning_engine_list.h`); a long list may be split into `game/tuning_list_<part>.h` files it includes |

**Headers and functions the engine calls:**
| Header | The engine uses |
|---|---|
| `game/world.h` | `World`, `GameSetup`, `WorldPhase` (`PHASE_PLAYING`, `PHASE_GAME_OVER`); `world_start / update / draw`, `world_set_speed`, `world_music_intensity`, `world_apply_autofire` (not with `GAME_ACCESS_NO_AUTOFIRE`), `world_cheat_set_immortal / skip_wave / clear_wave` (`world_cheat_skip_wave` returns the wave the game is at now, 0 for a game without waves: `app_skip_to_wave`). The fields the engine reads or writes: `GameSetup.mode`, `difficulty`, `seed`, `demo`, `speed_percent`, `infinite_lives` (the benchmark), and `ship` and `cheat_ship` unless the game has `GAME_FRONT_NO_LAUNCH`; `World.setup`, `mode`, `difficulty`, `phase`, `phase_time`, `cheated`, `cheat_immortal`, `shake_strength`, `events`. No score, wave, lives, craft or best: a game that keeps score hands them over through `GAME_SCORE_RUN` and `GAME_SCORE_BEST` |
| `game/demo_bot.h` | `demo_bot_input`: the scripted player of the attract mode |
| `game/backdrop.h` | `backdrop_draw`, `backdrop_draw_title`: what moves behind the menus |
| `game/tuning_list.h`, `data/tuning.cfg` | the game's own numbers, and any of the engine's defaults it changes (`core/tuning_engine_list.h`, `core/tuning_engine.cfg`) |
| `game/game_info.h` | the name, the save folder; optionally `GAME_WORD_WAVE / WAVES / CRAFT` |
| `game/ship.h` (optional: without it the engine's default, `src/defaults/game/ship.h`, one unnamed craft, always open, drawn as nothing, for a game with no craft to choose) | `ShipType` (its craft, `SHIP_COUNT` of them, the first always open; the save file keeps the others by position, `ship_<n>_unlocked`, so their names are the game's: 0.28), `ship_def` (a `ShipDef` holding at least `name`, `about`, `unlock_text`, `color`, and `speed`, `shot_speed`, `extra_shots` for the launch screen's line unless the game has `GAME_LAUNCH_LINES`), `ship_unlocked_by`, `ship_draw` |
| `states/howto.h` (engine) | the game defines `game_howto_pages`; a row may be a KEYS row, `HOWTO_KEYS_OF(ACTION_X)`, printed from the player's current bindings (0.30) |

**Optional lists** (a game without one gets the default in `src/defaults/game/`; the engine includes each through a one-line wrapper that `perdia_add_game` writes into the build folder, `<build>/<id>/lists/game/`, naming the game's list or the default, and a `CONFIGURE_DEPENDS` glob of their names re-runs the configure when one appears or goes, so a list added to a built folder is compiled in by the next build: `engine.optional_lists`, TD-020):
| List | What it adds |
|---|---|
| `game/events.def` | its own events, after the engine's ten (`core/events.h`); default: none |
| `game/stats.def` | its own lifetime stats, after the engine's (`systems/stats.h`); default: none |
| `game/sounds.def` | which sound each of its own events plays; default: none |
| `game/art.def` | its images, one `GAME_ART(ID, "path")` line each, all optional: the engine (`render/art.h`) loads those whose files exist and `art_get` returns NULL for the rest, so everything has a vector shape; default: none |
| `game/modes.def` | the game's name and one line for each of the engine's three modes, and for `CAMPAIGN` if it offers one (0.17: a mode left out is never offered, `game_mode_offered / step`; `core/game_mode.h` owns `GameMode`, `game_mode_name / about / daily_seed`; `core/difficulty.h` owns the four levels and `difficulty_profile`, with the numbers in the tuning files); default: the three modes in plain words |
| `game/sfx.def` | the game's own sounds, designed as data: `GAME_SFX(ID, "name", { design })`, `GAME_SFX_IMPORTANT(ID)` |
| `game/music.def` | its music tracks: `GAME_MUSIC(ID, "stem")` (default: one, `MUSIC_GAME`) |
| `GAME_ART_STREAMED` lines in `game/art.def` | big images streamed in and out, with 4K files |
| `game/actions.def` | its ACTIONS and AXES (input/input.h): each action's save name, the controls screen's words, flags, default keys, pad buttons and mouse button; each axis from two actions and a stick; optionally `#define GAME_CONTROLS_VERSION n` (0.28: a save made under an older one gets the new default bindings). The engine keeps only pause, the menu keys and the developer keys; without the list a game gets the default one (`src/defaults/game/actions.def`: move four ways, FIRE, JUMP, DASH, USE) |
| `game/ship.h` | its craft (the contract's row above); default: one unnamed craft, always open, drawn as nothing |
| `game/settings.def` | its own SETTINGS (systems/save.h): save name, words, how many values, default, the words for each value or a bar. Shown on the settings screen, saved as `game_<name>`, handed to `GAME_APPLY_SETTINGS` |

**Optional hooks:** a game names a function of its own in `game/game_info.h` and the engine calls it. Every engine file that asks
`#ifdef GAME_...` includes that header (the `engine.words` test checks, because a file that did not would find the hook off).
| Macro | The game's function answers |
|---|---|
| `GAME_MUSIC_WANTED(world, want[5])` | which track plays and which to have ready |
| `GAME_ART_WANTED(world, in_menus, want, max)` | which streamed images are wanted now (`in_menus`: the title's picture is on screen) |
| `GAME_ART_WANTED_ON(world, view, want, max)` | the same, told what is on screen: a `const ScreenView *` (`states/state.h`, `state_view`): the top, bottom and shown screens, a game shown, a game waiting under the menus (paused under SETTINGS), the menus' backdrop or the title's picture shown. Used instead of `GAME_ART_WANTED` when a game names both |
| `GAME_SOUND_FOR_EVENT(event, &id, &volume)` | a sound that depends on the event's value, or silence |
| `GAME_DAILY_SEED(date)` | the Daily run's seed, for a game that shipped with its own |
| `GAME_DAILY_LOCAL_DAY` | (no function) the Daily's day is the player's own date, not UTC's (`game_mode_daily_local`, `core/game_mode.h`); the screens then print the date without "UTC" |
| `GAME_STARTED_UP(save_folder)` | (no answer) once, in `app_init` before any player file is read: the save folder (ending in `/`), or NULL in an unattended run; for files brought over from an older version of the game (`app_started_up`, `core/app_hooks.c`) |
| `GAME_DEMO_MODE` | the mode the attract-mode demo plays |
| `GAME_LAUNCH_LINES(ship, lines, max)` | the launch screen's lines of numbers under a craft (`char lines[][LAUNCH_LINE_LEN]`, `states/launch_lines.h`), returns how many: 0 for none; without it, the engine's line of shot stats |
| `GAME_SHIP_ACHIEVEMENT(ship)` | the achievement that opens a craft (its id, or NULL): the craft is earned once it is unlocked |
| `GAME_BENCH_SCENES(&count)`, `GAME_BENCH_FRAME(world, scene, seconds)` | the benchmark's scenes (a table of `BenchScene`, `core/bench.h`), and what keeps the running scene heavy, once a frame |
| `GAME_ACHIEVEMENT_ICON(event)` | the default icon of an achievement on one of its events |
| `GAME_APPLY_SETTINGS(world, values)` | the values of its own settings (`game/settings.def`), after every change and every start of a game |
| `GAME_READ_STATS(world, stats)` | what the player has done before (the stats, read-only; a stat labelled `""` is a record kept off the stats screen), at the start of every played game: a campaign's open missions |
| `GAME_SCORE_RUN(world, entry)`, `GAME_SCORE_BEST(world, best)` | the game keeps score: a finished run's high-score entry (a `ScoreEntry *` to fill: `score`, `wave`, `ship`, and the `mark` it carries, 0..99, 0: none, kept in scores.cfg) and whether the run may enter the tables (false: a cheat, a slowed run, the demo); and the table's best for the World's mode and difficulty, handed at every start, for the HUD (`app_score_rank`, `app_show_best`, `core/app.c`). Without `GAME_SCORE_RUN` the game has no high scores: no HIGH SCORES row, hi-score line or name entry |
| `GAME_SCORE_MARK_WORD(mark)` | the word the high-score table shows beside the craft for a run's mark (or NULL) |
| `GAME_NO_JUMP`, `GAME_MOUSE_LOOK` | (no function) SPACE fires; no JUMP key or row |
| `GAME_RENDER_NATIVE` | (no function) `1`: new players start with RENDER on NATIVE (the window's own pixels) instead of 1080P; only the default, a saved choice and the Settings screen still win |
| `GAME_FRAME_INPUT(world, input)` | (no answer) every drawn frame of play, before `world_draw`: the App's `Input` (const), whose `mouse_dx_pending` / `mouse_dy_pending` are the mouse's motion since the last tick; the game keeps what its drawing needs in drawing-only fields of the World (a first-person view that turns with the mouse between ticks). The rules must not read them |
| `GAME_HOWTO_PICTURE(r, row, x, y, size, time)` | HOW TO PLAY: draws a row's vector shape while its image is not loaded (true: drawn; false: the screen draws a dot) (0.30) |
| `GAME_UI_THEME(theme)` | (no answer) the look of the engine's screens: the game changes the roles' colours it wants in the `UiTheme` it is given, filled with the defaults, and the face and layer of every screen's words (`face`, `heading_face`, `layer`: the parts' words through `screen_part`, a screen's own words through `screen_text`, the DEMO label, the toast; `ui/theme.h`); called once, before the first screen is drawn |
| `GAME_SFX_SET` | (no function) a folder's name, `"holo"`: at start-up the sounds are read from `assets/sfx/holo/<sfx_name>.wav` (sound set 1, `audio_load_sfx_set`), and a sound with no file keeps the synth's (not logged: one line says how many sounds the set gave, and a file that fails to load is logged); the screens' own are `menu_move`, `menu_select`, `menu_back`, `pause_open`, `pause_close`, `denied`, `achievement` |
| `GAME_GPU_SHUTDOWN(gpu)` | (no answer) the game releases GPU objects of its own (a pass of its own: pipelines, buffers, render targets), called at shutdown after the GPU is idle and before the renderer and the device go; made with `render/gpu_ledger.h`'s wrappers they are counted, and anything alive after the engine's own releases is logged as a leak (exit code 3 in a Debug build and in unattended runs) |
| `GAME_DEV_KEYS(world, input)`, `GAME_DEV_SCENE(world, stage)`, `GAME_DEV_HELP` | Debug builds: its own cheat keys, scene variables and help lines; with `GAME_DEV_SCENE_ALWAYS` (no function) the scene hook is called without `PERDIA_SCENE` too |
| `GAME_SNAP_READY(world)` | Debug and media builds: true when the moment a snapshot run should start from has come (a const World); until then nothing is saved and the run's times do not run (`core/snap.h`, `snap_wait`) |
| `GAME_PERF_LINES(world, lines, max)` | up to `max` lines of its own for the performance overlay (`char lines[][PERF_LINE_LEN]`, `ui/perf_overlay.h`), returns how many; called twice a second while the overlay shows (0.32) |
| `GAME_WORD_WAVE / WAVES / CRAFT` | (no function) the screens' nouns |
| `GAME_MOUSE_LOOK_ON(world)` | true while the pointer should be captured for mouse-look, false for a free pointer (a pointer stick, `input/pointer_stick.h`): asked every tick of play, so a game switches while it runs; used instead of `GAME_MOUSE_LOOK` when a game names both (`app_update_mouse_look`, `core/app_hooks.c`) |
| `GAME_WANTS_BACK(world)` | who gets "back" in play, once a tick before the World's tick (a `GameBack`, `states/play_back.h`): `GAME_BACK_PAUSES` (the default: Esc / Start and Backspace / pad B pause, or at game over go to the title), `GAME_BACK_TO_WORLD` (Backspace / pad B reach the World's `Input`: a screen it draws inside play closes with them; Esc / Start still pause) or `GAME_BACK_AND_MENU_TO_WORLD` (both reach it); `app_wants_back`, `core/app_hooks.c` |
| `GAME_FRONT_MENU(menu, flags)`, `GAME_FRONT_CHOSEN(action, setup)` | the title's rows (a `FrontMenu` handed filled with the arcade ones, `ui/front_menu.h`), and the route for one of the game's own actions (`FrontRoute`; for `FRONT_ROUTE_PLAY` it changes the `GameSetup` it is handed, filled as PLAY would start): a story's NEW GAME, CONTINUE, LOAD (`core/app_front.c`, `states/title.c`) |
| `GAME_FRONT_NO_LAUNCH`, `GAME_FRONT_NO_DEMO` | (no function) PLAY starts at once (and the engine fills no `GameSetup.ship` or `cheat_ship`); no attract demo (`app_front_flags`; its `no_scores` is true for a game without `GAME_SCORE_RUN`) |
| `GAME_ACCESS_NO_AUTOFIRE`, `GAME_ACCESS_NO_COLOUR_AID`, `GAME_ACCESS_NO_HUD_SIZE` | (no function) the accessibility screen leaves out that row (`access_rows`, `states/screen_tables.h`); with `GAME_ACCESS_NO_AUTOFIRE` the engine never calls `world_apply_autofire` |
| `GAME_ACCESS_NOTE_FLASHING / _COLOUR_AID / _SPEED / _AUTOFIRE / _HUD_SIZE / _SHAKE` | (no function, words) the accessibility screen's line about each option; the defaults (`core/words.h`) are an arcade game's, and the speed note speaks of high scores only with `GAME_SCORE_RUN` |
| `GAME_SCREEN_LAYOUT(screen, layout)`, `GAME_SCREEN_DRAW(renderer, art, screen, part_id, box, time)` | (no answer) a screen's parts: the game moves, restyles, removes and adds parts in the `ScreenLayout` it is handed, filled with the screen's default table, each time the screen opens (`screen` is a `ScreenId`: the hook is called for every one of the ten screens, so it looks at `screen` before it changes anything; `ui/screen_layout.h`, `ui/title_layout.h` and its three other title layouts, `states/screen_tables.h` for the other nine screens' tables, lines of words and own kinds of part; a screen worked through its menu and left with no MENU part gets its default back); and draws a `SCREEN_PART_GAME` part it added to any screen, in the box the layout gives it (a `const ScreenBox *`), with the App's art and the menus' clock (`app_screen_layout`, `app_screen_draw_part`, `core/app_front.c`; PerDia Orbit's title, pause menu and settings: `orbit/game/title.c`; the labs TITLE LAYOUT and SCREEN LAYOUT) |

The contract is what the two source games share today, not a designed interface: it changes as the ports (K5, K6) and game 3 show
what a game really needs. Known rough edges are in [TECH_DEBT.md](TECH_DEBT.md).

## Versions
The engine has a version (`VERSION` in `CMakeLists.txt`; the top entry of [CHANGELOG.md](CHANGELOG.md) is the current one). A game notes the one it was last built with
(`PERDIA_GAME_NEEDS_ENGINE` in `game.cmake`; since 0.44 a gate: a game that needs a newer engine than the one found stops the
configure, with a message naming the game, both versions and the engine's folder; test `engine.needs_engine_refuses`). The
build records which engine it was made from: the configure prints `PerDia Arcade Engine <version>, commit <hash>, in <folder>`,
and `--version` prints the game's version with the engine's and its commit (`-dirty` after the hash when the
engine's tracked files have uncommitted changes, `unknown` without git). [CHANGELOG.md](CHANGELOG.md)
lists, for each version, what a game must change and what it may now use. The rule (decided 2026-11-30): the contract may
change, and no compatibility shim is kept; a change to it updates the examples and the starter in the same
branch, and the CHANGELOG entry's migration line says what an older game does.

**Releases:** `tools/release/package.sh <game folder>` makes a game's Linux release: a Release build, its tests, `cmake
--install` of the game's component (the program in `game/` with its shaders, data and assets, the files and folders
`PERDIA_GAME_RELEASE_FILES` names at the same paths from the top: `tools/release/release_files.cmake`), SDL in `lib/` (the program's RPATH is `$ORIGIN/../lib`), the licences, the launcher
(`tools/release/launcher.sh`) and a README (`tools/release/README.md`, starting with the game's `ABOUT.md`: also the
GitHub Release's notes), checked to need no library but glibc's and SDL, then packed. The versions the
program prints come from `<build>/<id>/generated/perdia_version.h` (`PERDIA_GAME_VERSION`, by default the top-level project's
version). `.github/workflows/linux-release.yml` does it on GitHub for any game, and `release.yml` for the examples here.

**Media:** a game's README pictures and clips come from `tools/capture_media.py` and the game's list of shots
(`docs/media/shots.cfg`; here `docs/media/shots-<game>.cfg`), run against a Debug build or a Release build with
`-DPERDIA_MEDIA=ON`; the README's layout is [docs/README_STANDARD.md](docs/README_STANDARD.md). A shot may run another program of the
same build (`exe:`), so a `join` cuts between games: the engine's showreel (`docs/media/shots-engine.cfg`).

**What ships:** the engine and its example games draw vectors only. Sprites, music and other art belong to a game and are added
while it is being built; the engine's part is to make that a one-line change with a fallback.

## Rules that hold everywhere
- **The world is deterministic.** `world_update` is a pure function of the seed and the inputs; it never draws, plays a sound or
  touches the window. It emits events; the App hands them to the listeners (sounds, achievements, stats, craft unlocks).
- **No malloc in the game loop.** Pools are fixed arrays with `active` flags, embedded in the `World`.
- **Numbers live in `tuning.cfg`**, checked against `tuning_list.h` and baked in at build time; a Debug build re-reads the file with F7.
- **Everything has a vector fallback.** A missing image or music file is logged and the game carries on.
- **A snapshot run is unattended.** Started with `PERDIA_SNAP`, the game reads no keyboard or gamepad and writes no save, score,
  achievement or stats file (`App.unattended`), so it can be run beside someone's work and their saves. A benchmark
  (`PERDIA_BENCH`) and a `--check` run are unattended too. A recording's clock is fixed at 1/`PERDIA_SNAP_FPS` s a frame
  (30 unless set), and a game's `GAME_SNAP_READY` hook can hold the run until its moment (`core/snap.h`). A saved
  frame takes the scene alone; `PERDIA_SNAP_HUD` adds the interface's layers ("The frame, its layers and the interface").
- **A failed start says why.** Each step of `app_init` that can fail records its reason with `startup_fail` (the first one
  counts); `main` turns it into a message, a dialog and an exit code from 10 to 16 (`core/startup.h`).

## Tests
How much is built and run is `PERDIA_TESTS` (decided 2026-12-03: building every test with every game made each change
slow). `game`, the default in a game's own repository: the game's own tests, its size limits and its tuning file's bake,
no engine test. `engine`, the default in the engine's build (the short check): also the engine's tests, built with the
first game of `PERDIA_GAMES` only, and the repository's quick checks. `full`, set by the gate and by a release: also, with
every other game, the engine's tests that read a game's own lists, hooks or data (`PERDIA_ENGINE_TESTS_PER_GAME`:
`systems`, `input`, `achievements`, `core`, `launch`, `front`, `helpers`, `slots`, `run`, `parts`, `title`,
`screens_menus`, `screens_pages`), and the slow checks that configure or compile a project of their own
(`engine.new_game`, `engine.optional_lists`, `engine.needs_engine_refuses`, `engine.bake_text`). Among them (`<id>.systems`, `<id>.achievements`, `<id>.physics`, `<id>.render3d`, `<id>.run`: the run's rules and the shake replayed against a copy of the games' old code, every value compared), `<id>.names` (a game's own `Body`, `Sound`, `Voice` compile beside the engine's headers), `<id>.parts` (the pieces moved in from one game: `tests/test_parts.c`), `<id>.helpers` (the shared helpers, most checked bit for bit against a copy of the game code they came from), `<id>.world3d` (the height map, scatter, land drawing, fog, minimap, radar and lock sight, against copies of the original land, trees, land drawing and map and of the orbit example's radar and sight: every height, pad, tree, hit, queued tile and vertex), `<id>.land3d` (the same pieces put together as a game would, the source of the projected cookbook's land recipes: `tests/test_land3d.c`), `<id>.sfx` (every sound of the game and the engine against a frozen copy of the synthesiser as it was before a layer's `delay` and `restrike`, bit for bit, and those two fields on sounds of its own: `tests/test_sfx.c`), `<id>.noise3d`, `<id>.jobs` and `<id>.orbit3d` (the noise's pinned values, the queue with 0 and more workers, a circular orbit's radius and energy kept over twenty orbits), `<id>.layer`, `<id>.sdffont`, `<id>.ui`, `<id>.ui_screen`, `<id>.ui_backdrop`, `<id>.uiview` and `<id>.rig3d` (the interface, all on a collecting renderer with hand-made `UiInput`s: runs that remember their layer and kind, and what a capture takes; the baked font's tables, UTF-8, kerning, tabular digits and layout; every piece from the pointer and from the keys, a click counted once however many frames show a tick, and a frame's pass that changes nothing; a style's text refused line by line and the two shipped files giving the two built-in styles byte for byte, pins, the screen without a pointer; each backdrop within its vertex budget and the same for the same time and seed; a `UiView` from every renderer projecting where that renderer does and its ray passing through the point again, also a billion metres out; each rig's pose, the lag the same at 60 and 120 ticks, a blend with no jump), `<id>.ui_live` (the pieces after their first game: a Ui that is shown but not live, `ui_choice` from the keys and the pointer, a frame's pass that never writes through a piece's pointer and a tick's only when the person changed the value, a panel's height kept by its id, colours by role, the round vector face, an action's keys by name from the bindings, pins' labels moved clear of earlier ones and of panels), `<id>.title`, `<id>.screens_menus` and `<id>.screens_pages` (every screen as a table of parts, for each game: THE DEFAULT IS UNCHANGED. Each screen's drawing as it was written before it was a table is copied into its test as the reference, and the state's draw must give the same vertices bit for bit, in a handful of cases a screen; beside it the vertex count, run count and a rounded hash recorded from the old code for the sample game and the starter, and PerDia Orbit's launch and how to play. And the table is a table: moved as a whole, every part is drawn that much further on; an own part given half its box elsewhere is drawn inside it; the pointer's rows are where the menu's rows are drawn; a game's hook gets its own table. `title`: the title, its three other layouts and the table's own functions; `screens_menus`: pause, settings, accessibility, controls, launch; `screens_pages`: how to play, high scores, achievements and stats, the name entry; the method is in `tests/screen_test.h`), `<id>.screen_parts` (the kinds the tables share beyond the title's: the veil and the panel, a backdrop drawn in code, the colour roles and a part's opacity, a drawing made for one box shown in another, a menu's rows in the real font), the game's own
(`sample.sample`, `arena.arena`, `rooms.rooms`, `orbit.orbit`, `orbit.orbit_parts`, `labs.labs` (every lab of `labs/game/labs.def`: played by its bot, replayed from the same seed, drawn) and `labs.labs_interface` (the interface labs' own checks, UI, UI SCREEN, TITLE LAYOUT and SCREEN LAYOUT: what the bot reached with its keys and pointer, and that the pointer picks the menu row a table draws under it), and the starter's `starter_game.starter_game`), the tuning bake's refusal of a broken file, and the size limits (`tools/check_sizes.py`, which also checks the
game's folder), and, for a game whose folder has `docs/media/shots.cfg`, `<id>.shots` (the media tool reads its shots file). Some test the engine alone (the five since 0.43: `engine.needs_engine_refuses`, a game that needs a newer engine stops the configure; `engine.host`, the host runtime's input, ticks and fixed clock linked with `perdia` alone, which is also the proof that a host needs no game; `engine.bake_font`, the font bake run again gives the file the build compiled, byte for byte: `tests/check_bake_font.cmake`; the three added with the 0.36 review's fixes: `engine.tuning_refuses_unknown` and `engine.tuning_refuses_range`, the bake's refusal of one mistake each, matched by its message, and `engine.tuning_spelling`, a number baked as the value it reads; and `engine.bake_text` and `engine.optional_lists`): `engine.capture_media` (`tools/capture_media.py` reads a shots file as meant, refuses each kind of mistake and checks a JPEG's and a WebP's size from bytes, with no game or display: `tests/check_capture_media.py`; the example games' `docs/media/shots-<game>.cfg` read cleanly), `engine.release_files` (a game's release files keep their paths and replace
none of the release's own parts: `tests/check_release_files.cmake`), `engine.words`, `engine.api_reference` (every public header's page in
`docs/reference/` is what its comments say: `tools/api_index.py`, whose `--write` makes the pages from each header's opening block, Example and the comment above each declaration), `engine.api_index_parse` (that generator reads a made-up header as meant), `engine.docs` (links, anchors, verbatim snippets, the contents table and the structure of every Mermaid diagram: `tools/check_docs.py`), `engine.parts` (every file in one part, includes that follow the parts: `tools/check_parts.py`), `engine.new_game` (`tools/new_game.py` makes and configures a game from every starter, and warns when the save names it is given are another game's: `tests/check_new_game.py`), `engine.tuning_parts` with `engine.tuning_parts_missing` (the bake reads a list
split into parts), and `engine.tuning_override` (a game's value for one of the engine's numbers replaces the default:
`tests/check_tuning_override.cmake`), `engine.bake_text` (a text file baked into the program holds exactly its bytes, past 64 KB, and compiles with the warnings made errors: `tests/bake_text/check_bake_text.cmake`). The engine's tests take nothing for granted about a game's lists: no event, number or sound of a particular name.

clang-tidy (`cmake --build build --target tidy`, `.clang-tidy`) reads every `.c` under each game's `game/`, subfolders
included. A file with no `.clang-tidy` in its folder or any folder above it (a game in its own repository, usually) is
read with the engine's, passed by `--config-file`; a game's own `.clang-tidy`, where it has one, wins (the walk up is
done when CMake configures; the two lists are `tidy_sources.txt` and `tidy_sources_engine_config.txt` in the build folder).
It reads the tests as well as the code (decided 2026-11-29, TD-019):
the engine's `tests/*.c` once for each game that builds them (all of them with the first game, the per-game ones with each), and the `tests/*.c` of each game whose `game.cmake` sets
`PERDIA_GAME_TIDY_TESTS` (optional, so a game whose tests were never analysed is not failed by the change; every game in
this repository and the starter set it). A check the next lines rely on (a
pointer they read through) is a `REQUIRE` (`tests/test_common.h`: count the failure and leave the test function), so a
failed test reports instead of crashing, and the analyser sees the same.


## The gate: the starter
Decided 2026-11-30: the compatibility surface is the starter, not every game built on the engine (three starters, one
per kind, until 2026-12-01; since then one blank starter, with 2D and 3D kept up by the examples and the labs).
`tools/check_games.sh <build> [<before>]` is the gate, run before a release: one build folder with the examples here
and the starter as it is and as a game generated from it by `tools/new_game.py`; one `ctest` run (`PERDIA_CHECK_JOBS`
threads, 12 unless set). A game from its own repository is added with `PERDIA_CHECK_GAMES` ("/path/a;/path/b"), and
its replay fingerprints, if it has a replay tool, are compared with an earlier run's. A game outside the repository
finds the engine beside it (`../perdia-arcade-engine`) or where `-DPERDIA_ENGINE_DIR=` says; it is allowed to lag and is
fixed when it is next worked on (CHANGELOG.md's migration lines say how).
