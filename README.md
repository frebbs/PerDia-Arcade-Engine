<h1 align="center">P E R D I A &nbsp; A R C A D E &nbsp; E N G I N E</h1>

<p align="center"><b>An engine for neon arcade games in 2D and projected 3D, written in C.</b><br>
Fixed shooters, side views over generated hills, mazes that build themselves, and fighters flying every way up round a
ring station, all drawn as glowing vectors.</p>

<p align="center">
  <img src="docs/media/arcade-showreel.webp" alt="A reel of the engine at work: the arena's neon hills with walkers and flyers, PerDia Orbit's dive through a station's dock and a fight by its ring, the Kepler lab's orbits, the people lab's town, and the arena through the CRT filter" width="800"><br>
  <sub><b>Drawn live, no image files:</b> the arena, PerDia Orbit, two labs, and the arena again through the CRT filter.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; Linux &middot; HDR bloom &middot; vectors only &middot; no editor, no scripting language &middot; engine 1.1</sub></p>

<p align="center"><sub>Published from a private working repository in my own GitLab, which keeps the full history from the very first commit. This public copy is squashed at each release, so <a href="CHANGELOG.md">CHANGELOG.md</a> is the history here.</sub></p>

<p align="center">
  <a href="docs/MAKING_A_GAME.md"><b>Make a game</b></a> &nbsp;&middot;&nbsp;
  <a href="docs/guide/cookbook-2d.md">2D cookbook</a> &nbsp;&middot;&nbsp;
  <a href="docs/guide/cookbook-projected.md">Projected 3D cookbook</a> &nbsp;&middot;&nbsp;
  <a href="docs/reference/README.md">Reference</a> &nbsp;&middot;&nbsp;
  <a href="labs/README.md">Labs</a> &nbsp;&middot;&nbsp;
  <a href="DEVELOPERS.md"><b>For developers</b></a> &nbsp;&middot;&nbsp;
  <a href="CHANGELOG.md">Changelog</a>
</p>

---

PerDia Arcade Engine makes arcade games that are drawn, not painted: every shape is a line, a fill or a glow, sent
through one 2D batch and bloomed over in HDR. It is for **2D** games (a fixed shooter's field, a side view with gravity,
top-down rooms and mazes) and for **projected 3D** games (real perspective, every point projected on the CPU and sorted
far to near, with no depth buffer: glowing edges over dark faces, the look of the vector arcades, every way up when the
camera rolls). A game is a folder of C files and a few lists; the engine owns the window, the renderer, sound, the
menus, settings, saves, scores, achievements, an attract-mode demo and the test runner, so a game plays, saves and
tests itself before it has any art.

It is one of two sibling engines. **PerDia Arcade Engine** (this one) is for flat and projected-3D arcade games;
**PerDia Engine** is for lit, depth-buffered 3D: first-person games and worlds seen from inside. They began as one
project and were split on 2026-12-04 ([MIGRATION.md](MIGRATION.md)).

## ▸ See it

<table>
  <tr>
    <td width="50%"><img src="docs/media/orbit-fight.webp" alt="PerDia Orbit: a fighter over a blue wireframe ring station and a purple gas giant, raiders closing in, a lock bracket on one of them, then an explosion on the hull"><br>
      <sub><b>A fight by the ring (projected 3D):</b> collisions, a target lock, a radar and a weapon rack, all through the 2D batch.</sub></td>
    <td width="50%"><img src="docs/media/arena-gameplay.webp" alt="The arena: a glowing figure runs over green neon hills firing at an angle, flyers diving from a violet sky with a ringed planet, far ridges sliding past at different speeds"><br>
      <sub><b>A side view (2D):</b> land generated as the game moves, a following camera, three layers of ridges in parallax.</sub></td>
  </tr>
</table>

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-hull.jpg" alt="A fighter above the ring station's wrapping hull grid, with a swarm of pink cells bursting on the hull beside the hub"><br>
      <sub><b>The hull:</b> a torus grid that wraps both ways, with a swarm spreading over it.</sub></td>
    <td width="33%"><img src="docs/media/labs-sphere3d.jpg" alt="A lit ringed planet and a small moon on a dark sky"><br>
      <sub><b>Planets:</b> lit spheres with rings that split behind and in front.</sub></td>
    <td width="33%"><img src="docs/media/arena-crt-on.jpg" alt="Neon pines and ridges at full size through the CRT filter, with scanlines and red and blue fringes on every line"><br>
      <sub><b>CRT filter:</b> scanlines, colour fringing, a vignette.</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/labs-tilemap-minimap.jpg" alt="A generated map of rooms and corridors in blue neon, the walls bright where they have been seen, a map of the whole in the corner"><br>
      <sub><b>Generated maps:</b> rooms and corridors from a seed, and the map of what was seen.</sub></td>
    <td width="33%"><img src="docs/media/labs-title-layout.jpg" alt="A title screen made of parts, in neon letters, with a hexagon beside the menu"><br>
      <sub><b>Screens as tables:</b> a title laid out from parts a game moves and restyles.</sub></td>
    <td width="33%"><img src="docs/media/orbit-dock.jpg" alt="The fighter flying into the dock of the station's hub, a tunnel of green neon rings ahead"><br>
      <sub><b>The dock:</b> walls reach past the camera and are cut at its near plane.</sub></td>
  </tr>
</table>

## ▸ What it can do

Every part below names the headers that do it (the pages in [docs/reference/](docs/reference/README.md) are made from
them), the clip or still shows it, and the "How to use it" line says where to learn it. Each is tried on its own in a lab
(see In the box, below).

### Glowing vectors, bloom and the CRT filter

<table>
  <tr>
    <td width="50%"><img src="docs/media/arena-crt-off.jpg" alt="A 640 by 360 piece of the arena at full size: neon pines, ridges and a glowing ground line, clean edges"><br>
      <sub><b>Bloom only</b>, a piece of the frame at its own size.</sub></td>
    <td width="50%"><img src="docs/media/arena-crt-on.jpg" alt="The same piece through the CRT filter: scanlines, red and blue fringes, darker corners"><br>
      <sub><b>With the CRT filter</b> (`PERDIA_CRT=1`, or the CRT EFFECT setting).</sub></td>
  </tr>
</table>

Everything is lines, fills and sprites in a batch of vertices (`render/renderer.h`), drawn in over-bright
colours by the neon helpers (`render/neon.h`). The scene goes into a 16-bit float HDR target with 4x MSAA,
a bloom mip chain spreads the glow and a tone-mapping pass squeezes it back; the optional CRT filter adds scanlines,
colour fringing and a vignette (`render/postfx.h`). The interface is drawn after those passes, at the window's
own pixels (`render/layer.h`). **How to use it:** [the 2D cookbook](docs/guide/cookbook-2d.md), "I want ..." table; the LAYERS lab.

### Side views: generated land, gravity, parallax

<p align="center"><img src="docs/media/arena-gameplay.webp" alt="The arena's gameplay: the figure runs and jumps over generated hills while flyers dive" width="640"></p>

Land is a height map with water and bridges (`physics/ground.h`) that a generator fills chunk by chunk as the game
moves, each chunk a pure function of the seed and its number, so walking back finds the same hills
(`physics/landgen.h`). Bodies fall, climb gentle slopes, jump and are stopped by solid blocks
(`physics/blocks.h`). A camera follows and clamps (`render/camera.h`), ridges slide past at their own speeds
(`render/parallax.h`), and hits add trauma to a screen shake (`render/shake.h`) over pooled particles
(`render/particle.h`). **How to use it:** [the 2D cookbook](docs/guide/cookbook-2d.md), "Land with gravity"; read `arena/`.

### Fixed shooters

<p align="center"><img src="docs/media/sample-gameplay.webp" alt="The sample game: a small ship along the bottom of the screen shooting magenta pods that come down in waves, with a combo counter climbing" width="640"></p>

The smallest game is the template: shots, pods and particles live in fixed pools with `active` flags and no
allocation in the loop (`physics/shots2d.h`), points scale with the difficulty, an extra life comes every so many points
and hits in quick succession raise a combo (`systems/run.h`). Cover that chips and grows back
(`physics/cellwall.h`) and a blight spreading over a grid (`physics/spread.h`) are there when a shooter wants
them. A starfield streams by in layers, with warp streaks, comets and dust (`render/starfield.h`).
**How to use it:** [the 2D cookbook](docs/guide/cookbook-2d.md); read `sample/`.

### Top-down rooms, generated maps and flow fields

<p align="center"><img src="docs/media/rooms-gameplay.webp" alt="The rooms game: a hero walks the corridors of a generated map of violet-walled rooms, finds a key, opens chests, and is chased by crawlers" width="640"></p>

A map of rooms and corridors comes from a seed, every room reachable from every other (`physics/mapgen.h`) in a grid of
cells where things slide along walls (`physics/tilemap.h`); one flow field per target tells every enemy the next step
round the walls (`physics/flow.h`); a minimap shows what has been seen (`ui/tilemap_minimap.h`). The same seed gives the
same map, so a level can be a number and a DAILY run the same for everyone. **How to use it:** [the 2D cookbook](docs/guide/cookbook-2d.md); read `rooms/`.

### Projected 3D

<p align="center"><img src="docs/media/orbit-dive.webp" alt="PerDia Orbit: the fighter dives through the station's dock, walls of neon lines rushing past" width="640"></p>

A perspective camera, or one that rolls, projects points of the world (`render3d/view3d.h`, `render3d/orient3d.h`); a
painter queue draws everything far to near (`render3d/painter3d.h`) because there is no depth buffer; meshes are
data, faces dark with neon edges (`render3d/mesh3d.h`); lines and triangles are cut at the near plane so a wall that
reaches past the camera does not vanish (`render3d/clip3d.h`). Orientation is a quaternion, so a craft loops and
rolls without locking. Stars and dust (`render3d/sky3d.h`), 3D particles (`render3d/particle3d.h`) and a wrapping height-map land
(`physics/heightmap.h`, `render3d/landdraw.h`) complete the kit. The trade is named in the guide: overlapping solids seen
from inside can sort wrongly. **How to use it:** [the projected cookbook](docs/guide/cookbook-projected.md); read `orbit/`.

### Flight, cameras and the feel of speed

<table>
  <tr>
    <td width="50%"><img src="docs/media/labs-rig3d.jpg" alt="An orbit camera over a grid with three pillars and a pink craft, a ring projected on a pillar's top by the pointer"><br>
      <sub><b>Rig 3D:</b> first, third, orbit and top rigs, blended; pillar tops pinned by the interface.</sub></td>
    <td width="50%"><img src="docs/media/labs-speedfx.jpg" alt="A jump tunnel: concentric blue rings and streaks round a bright point"><br>
      <sub><b>Speed FX:</b> a wider view at speed, and a jump tunnel.</sub></td>
  </tr>
</table>

A chase camera eases after a craft in the craft's own frame, or sits rigid in it for a cockpit (`render3d/chase3d.h`). A
camera rig is a rule that places the eye from a subject and the look controls (first person, third person on a boom,
orbit, top-down map) with a smooth blend between rigs (`render3d/rig3d.h`). Speed shows as a field of view that opens
with it and a tunnel of rings and streaks for a jump (`render3d/speedfx3d.h`); shake moves the eye along its own right and up
(`render3d/shake3d.h`). **How to use it:** [3D recipes](docs/guide/07-3d-recipes.md); the RIG 3D and SPEED FX labs.

### Orbits, planets and worlds larger than floats

<p align="center"><img src="docs/media/labs-kepler.webp" alt="The Kepler lab: a yellow sun with planets on elliptical orbit rings, a probe bending its path in a planet's gravity well" width="640"></p>

A body on an orbit is placed from the clock alone (Kepler's way), so nothing drifts, a test can ask where it is at any
moment and time may run a thousand times faster at no cost (`render3d/kepler.h`). A craft can instead be stepped
by a planet's pull and its own thrusters, beside its clock ghost, with the planet's shadow as a cone
(`render3d/orbit3d.h`). Lit spheres and rings are drawn from their outline, exact at any size
(`render3d/sphere3d.h`); far bodies are moved in and shrunk so the picture holds (`render3d/farscale3d.h`); and places
are kept in doubles with a floating origin, so a scene a billion metres out stays still instead of snapping to a 64 m grid
(`render3d/dvec3.h`). **How to use it:** [3D recipes](docs/guide/07-3d-recipes.md); the KEPLER, ORBIT 3D, SPHERES, FAR BODIES and DVEC3 labs.

### Combat: target lock, radar, cockpit

<table>
  <tr>
    <td width="50%"><img src="docs/media/orbit-lock.jpg" alt="PerDia Orbit: a fighter by the ring station in front of a gas giant, a lock bracket round a raider, a radar and a weapon rack on the HUD"><br>
      <sub><b>PerDia Orbit:</b> lock bracket, radar and weapon rack.</sub></td>
    <td width="50%"><img src="docs/media/labs-cockpit.jpg" alt="The cockpit lab: an orange canopy frame, a speed tape, an attitude ball and a throttle bar over a starfield"><br>
      <sub><b>Cockpit lab:</b> a canopy frame and dash gauges that sway with the craft.</sub></td>
  </tr>
</table>

A falling or flying shot can be aimed at a moving target from a moving shooter, and a lock builds on the candidate nearest
the line of the guns (`physics/aim3d.h`); the sight draws closing brackets and a lead ring (`ui/reticle.h`). Collisions
are small pure functions on balls, boxes, capsules, cylinders, rays and swept balls (`physics/collide3d.h`). Round the
play: a radar in the craft's own axes with stalks for height (`ui/radar.h`), a map of a wrapping world
(`ui/minimap.h`), a canopy and dash gauges (`ui/cockpit.h`) and a rack of weapons with ammo and levels
(`systems/rack.h`). **How to use it:** [the projected cookbook](docs/guide/cookbook-projected.md); the COCKPIT lab.

### Light, sight and shape in 2D

<table>
  <tr>
    <td width="33%"><img src="docs/media/labs-fog2d.webp" alt="The fog lab: shapes in a dark room lit only by a lantern and lamps, dimmed by distance from the light"><br>
      <sub><b>Fog 2D:</b> darkness with holes round lights.</sub></td>
    <td width="33%"><img src="docs/media/labs-eyeview.jpg" alt="Shapes seen from above with an eye and its fan of rays, and below them the single line of light the eye sees, dimmed by fog"><br>
      <sub><b>Eye-view:</b> a 2D world as one line of light.</sub></td>
    <td width="33%"><img src="docs/media/labs-poly2d.jpg" alt="Turned polygons, one pushed out of another along an arrow, a ray stopped at an edge"><br>
      <sub><b>Poly2D:</b> collisions by shape.</sub></td>
  </tr>
</table>

A see-through black is laid over the world, clear round each light and solid far from every one, and a game dims what
glows by the same light (`render/fog2d.h`). An eye that lies in a plane sees it as a line of light, one value per
direction, dimmed by fog: a raycaster's view, a stealth game's sight lines, a Flatland (`render/eyeview.h`). Turned convex
polygons collide by their shape with the separating axis test, with the least push-out, the corners that poked in and
rays (`physics/poly2d.h`). **How to use it:** [2D recipes](docs/guide/06-2d-recipes.md); the FOG 2D, EYEVIEW and POLY2D labs.

### Places, people and traffic

<p align="center"><img src="docs/media/labs-people2d.webp" alt="The people lab: a small town of walled buildings where people walk to their schedules on a fast clock, saying lines like MORNING BELL and HOME AT LAST" width="640"></p>

A world of several places joined by doors, with a fade between them and a locked door with its key (`systems/places2d.h`);
people who keep a schedule of stops by time of day, walk planned paths round the walls and say a bark at each stop
(`systems/people2d.h`); and routes of waypoints where far movers are placed by time alone and near ones are steered
as bodies, within a budget (`systems/route.h`). **How to use it:** [2D recipes](docs/guide/06-2d-recipes.md); the PEOPLE 2D, DOORS 2D and ROUTES labs.

### Talk and logbooks

<table>
  <tr>
    <td width="50%"><img src="docs/media/labs-dialogue.jpg" alt="The dialogue lab: a speaker box at the bottom with a name, a line and two choices, two shapes above"><br>
      <sub><b>Dialogue:</b> typed lines, pages, speakers, a choice.</sub></td>
    <td width="50%"><img src="docs/media/labs-journal.jpg" alt="The journal lab: a panel with three tabs, a list of entries with unread marks and the chosen entry's words"><br>
      <sub><b>Journal:</b> tabs, unread marks, saved to text and read back.</sub></td>
  </tr>
</table>

Dialogue, choices and cut-scenes are text, read by `systems/script.h` (the format is [docs/script_format.md](docs/script_format.md)):
lines, a choice, flags and branches, and a verb list the game extends. `ui/dialogue.h` is the box that plays a script,
typing lines out and paging long ones. A journal keeps entries by key between sessions (`systems/journal.h`), drawn
as a tabbed panel (`ui/journal_draw.h`). **How to use it:** [the cookbook for every kind](docs/guide/cookbook-shared.md); the DIALOGUE, SCRIPT and JOURNAL labs.

### An interface toolkit, with looks as text

<p align="center"><img src="docs/media/labs-ui.jpg" alt="The UI lab at full size: on the left readings (words, values, a bar, key prompts), on the right things to act on (a switch, a slider, a stepper, a choice, a list)" width="800"></p>

<table>
  <tr>
    <td width="50%"><img src="docs/media/labs-ui-screen.jpg" alt="The UI screen lab: labels pinned to bodies in a world, an options overlay with tabs and a slider over it"><br>
      <sub><b>Pins and an overlay:</b> labels pinned to the world, options over it.</sub></td>
    <td width="50%"><img src="docs/media/labs-title-layout.jpg" alt="A title made of parts: neon letters, a tagline, a menu and a hexagon, in one of four layouts"><br>
      <sub><b>Screens as tables of parts</b> a game moves, restyles and adds to.</sub></td>
  </tr>
</table>

Panels, readings, buttons, switches, sliders, steppers, choices and lists are function calls in immediate mode, usable with
the pointer, the keys or a pad, and drawn after the post-effects in the clean look (`ui/ui.h`). A look is a style
read from text (three ship: `assets/styles/neon.style`, `clean.style`, `round.style`); an options or help
screen opens over the live world or a backdrop made of arithmetic (`ui/ui_screen.h`, `ui/ui_backdrop.h`); key prompts are
named from the player's own bindings (`ui/ui_keys.h`); and labels pin to things in a 2D camera or a projected view alike
and make room for each other (`render/uiview.h`). Every screen round a game is a table of parts, drawn in order, that a game
may move, resize, restyle or add to (`ui/screen_layout.h`, `ui/title_layout.h`, `ui/theme.h`).
**How to use it:** [screens and HUD](docs/guide/05-screens-and-hud.md); the UI, UI SCREEN, TITLE LAYOUT and SCREEN LAYOUT labs.

### Modes, difficulty, scores, achievements and saves

<table>
  <tr>
    <td width="33%"><img src="docs/media/orbit-launch.jpg" alt="PerDia Orbit's launch screen: mode, difficulty and fighter to choose, the fighter drawn with its numbers"><br>
      <sub><b>Launch:</b> mode, difficulty, craft, each with its lines.</sub></td>
    <td width="33%"><img src="docs/media/orbit-high-scores.jpg" alt="PerDia Orbit's high-score table for Classic, Normal: ten rows with initials, score, wave and fighter"><br>
      <sub><b>High scores:</b> one table per mode and difficulty.</sub></td>
    <td width="33%"><img src="docs/media/orbit-achievements.jpg" alt="PerDia Orbit's achievements screen, a list of unlocked achievements with their descriptions"><br>
      <sub><b>Achievements and stats:</b> from the game's own list.</sub></td>
  </tr>
</table>

The engine owns the ways to play: Classic, Endless and a Daily run (the same waves for everyone), and an optional
Campaign of missions, at four difficulties that are rows of numbers rather than checks in the code
(`core/game_mode.h`, `core/difficulty.h`). It keeps a top-10 table per mode and difficulty
(`systems/scores.h`), achievements that a text file defines and game events unlock (`systems/achievements.h`),
lifetime stats (`systems/stats.h`) and slots for a story's progress (`systems/slots.h`). Gameplay never calls them: the
rules emit events and listeners do the rest. The gameplay numbers a designer would tune live in the game's
`data/tuning.cfg`, baked into the build and re-read with a key while playing (`core/tuning.h`).
**How to use it:** [rules, lists and numbers](docs/guide/03-rules-and-lists.md).

### Controls, settings and accessibility

<table>
  <tr>
    <td width="33%"><img src="docs/media/arena-controls.jpg" alt="The arena's controls screen: every action with its first and second key and mouse button, a device switch at the top"><br>
      <sub><b>Controls:</b> built from the game's list of actions, rebindable.</sub></td>
    <td width="33%"><img src="docs/media/arena-accessibility.jpg" alt="The accessibility screen: reduce flashing, colour aid, game speed, auto-fire, HUD size and screen shake"><br>
      <sub><b>Accessibility:</b> flashing, colour aid, speed, auto-fire, HUD size, shake.</sub></td>
    <td width="33%"><img src="docs/media/orbit-settings.jpg" alt="PerDia Orbit's settings screen: the engine's graphics and sound settings and the game's own, mouse speed, invert pitch, view"><br>
      <sub><b>Settings:</b> the engine's own and the game's, side by side.</sub></td>
  </tr>
</table>

A game lists its actions in its own words and default keys, pad buttons and mouse button (`game/actions.def`); game code
asks "is FIRE down?", never "is space down?" (`input/input.h`); the controls screen is built from that list and rebinds it.
The accessibility screen offers reduced flashing, a colour aid (danger told by shape, not hue), game speed, auto-fire, a
larger HUD and the amount of screen shake; settings keep the frame-rate cap, vsync and the render size, and a game adds its own.
**How to use it:** [controls and settings](docs/guide/04-controls-and-settings.md).

### Two kinds of text

<p align="center"><img src="docs/media/labs-sdffont.jpg" alt="The SDF font lab: Inter Regular and SemiBold at cap heights 12 to 96 beside the vector font's display face, kerned pairs and a number in tabular and proportional digits" width="640"></p>

The vector font draws every printable ASCII character as strokes in three faces (display, reading and a round one), with
measuring, wrapping and styled text: weight, slant, a gradient, a shadow (`render/vecfont.h`). For interfaces that are read
rather than glanced at, Inter is baked at build time into a distance-field atlas, so one atlas draws sharp text at any size
at 1080p and at 4K, with kerning, Latin-1 and tabular digits, and no font file is opened while the program runs
(`render/sdffont.h`). **How to use it:** [screens and HUD](docs/guide/05-screens-and-hud.md); the VECFONT and SDF FONT labs.

### Sound from numbers

<p align="center"><img src="docs/media/labs-synth.jpg" alt="The synth lab: three sounds to pick, ding-dong, a bell rung thrice and a blip and its echo, each beside its waveform drawn with and without the delay and restrike layers" width="640"></p>

Every sound effect is generated when the game starts from a waveform, a pitch sweep, a volume envelope and a filter, the way
the arcade chips did, so a sound is a line of numbers in `game/sfx.def` and needs no file (`audio/sfx.h`); a layer can start late or
strike each stepped note again for bells and echoes. Game events become sounds through a table, so changing what a hit
sounds like never touches the rules (`audio/sound_events.h`). Music is Ogg Vorbis, decoded on a worker thread when a
track is wanted, with an optional calm layer (`audio/music_stream.h`). **How to use it:** [the cookbook for every kind](docs/guide/cookbook-shared.md); the SYNTH lab.

### Tests, bots and measuring

<p align="center"><img src="docs/media/arena-perf.jpg" alt="The performance overlay over the arena: frames a second, average and 99th-percentile frame time, the CPU's own time, vertices and draw runs, GPU memory and a frame-time graph" width="640"></p>

The world is a pure function of its seed and the input: no drawing, no sound, no clock in the rules, so tests run them
headless and a bot session replayed from the same seed ends the same, byte for byte. A renderer that only collects
vertices (`renderer_begin_collect`) lets tests check what drawing code draws with no GPU. Bots play through the same input
path as a person (the attract-mode demo is one). F12 opens the performance overlay shown above; `PERDIA_BENCH=1`
runs the benchmark. Measured on the reference machine (Ryzen 9 9950X, Radeon RX 7900 XT, Linux), in a Release build with
vsync off, PerDia Orbit's demo at 3840 x 2160 averaged 0.47 ms a frame (about 2,100 frames a second, 99th percentile
1.6 ms), with at most 22,791 of the batch's 65,536 vertices in a frame; rendered at 1080p it averaged 0.19 ms.
**How to use it:** [testing, looking and measuring](docs/guide/08-testing.md).

## ▸ In the box

### Example games

Four small, fully commented and tested games, one of each kind, and the starter a new game is made from.

| Game | Kind | What it is |
|---|---|---|
| **Sample** (`sample/`) | 2D, fixed shooter | The smallest game: a ship along the bottom, waves of pods coming down, lives and a combo. The template, and the game the engine's own tests are built with. |
| **Arena** (`arena/`) | 2D, side view | An armoured figure walks, jumps and fires through a world generated as he goes: hills, plateaus, pools, bridges, crates, parallax. |
| **Rooms** (`rooms/`) | 2D, top-down | Hand-made rooms, or generated maps of rooms and corridors (ENDLESS, DAILY) with chests, a key and crawlers that find the way. |
| [**PerDia Orbit**](orbit/README.md) (`orbit/`) | Projected 3D | A fighter flying every way up round a ring station: raiders, bombers, a swarm on the hull, a weapon rack, a target lock, a radar. |
| **The starter** (`starter/`) | Blank | One shape that moves round an empty field, with the engine's menus around it; what `tools/new_game.py` copies. |

### Labs: one small world per feature

One program, `perdia_labs`, holds a small world, a lab, for each engine feature (39 of them) so a feature can be seen,
played and tested on its own, with no game round it. Every new feature comes with its lab, and one test plays, replays and
draws them all. The full table, with the keys of each, is [labs/README.md](labs/README.md).

<table>
  <tr>
    <td width="33%"><img src="docs/media/labs-tilemap-minimap.jpg" alt="Tile map minimap lab: a generated map walked top-down"><br><sub><b>Tile map minimap</b></sub></td>
    <td width="33%"><img src="docs/media/labs-routes.jpg" alt="Routes lab: forty movers on four routes, the near ones circled"><br><sub><b>Routes:</b> far by time, near steered.</sub></td>
    <td width="33%"><img src="docs/media/labs-sphere3d.jpg" alt="Spheres lab: a lit ringed planet and a moon"><br><sub><b>Spheres</b></sub></td>
  </tr>
</table>

| Group | Labs |
|---|---|
| Drawing and text | HELLO, LAYERS, PARTICLES, SDF FONT, VECFONT, THEME FACE |
| Worlds and physics | FOG 2D, EYEVIEW, POLY2D, TILE MAP MINIMAP, DOORS 2D, PEOPLE 2D, ROUTES, NOISE 3D |
| 3D and space | COCKPIT, DVEC3, FAR BODIES, KEPLER, ORBIT 3D, ORTHO PICK, RIG 3D, SPEED FX, SPHERES |
| Interface and screens | UI, UI SCREEN, TITLE LAYOUT, SCREEN LAYOUT, STORY FRONT END, WANTS BACK, LAUNCH LINES, JOURNAL, DIALOGUE, SCRIPT |
| Input | POINTER STICK, TRACKPAD |
| Saves, sound and engine | SAVE SLOTS, SYNTH, BAKE TEXT, JOBS |

### Tools

| Tool | What it does |
|---|---|
| `tools/new_game.py` | Makes a new game's repository from the starter, with its own instructions and two helper agents |
| `tools/capture_media.py` | Records this page's pictures and clips from the shots files in `docs/media/`, in game time, on a throwaway profile |
| `tools/check_games.sh` | The gate before a release: the engine's tests, the examples, the starter as it is and as a generated game, with sanitizers |
| `tools/release/package.sh` | Builds, tests and packs a Linux tarball of a game with its own SDL 3 and a launcher that says what is missing |
| `tools/api_index.py` | Makes the reference pages in `docs/reference/` from the headers' comments; a test fails when a page differs |
| `tools/check_parts.py`, `tools/check_sizes.py`, `tools/check_words.py`, `tools/check_docs.py` | The structure checks: parts and includes, file and function sizes, game words kept out of the engine, links and snippets in the docs |
| `tools/bake_font.c`, `tools/bake_tuning.py`, `tools/gen_sfx.py` and others | Build-time bakes of the real font and the tuning file, and asset helpers |

### Tests

| Tier | What runs | How |
|---|---|---|
| The short check | The engine's tests (83 in a build of all five folders), the quick repository checks (docs, reference pages, parts, words, sizes), and each folder's own tests | `ctest --test-dir build` (`PERDIA_TESTS=engine`, the default here) |
| Full | Also the engine's per-game tests for every game and the slow checks (a generated game is configured and built) | `-DPERDIA_TESTS=full` |
| The gate | Everything above for the examples and the starter in one build, with ASan and UBSan | `tools/check_games.sh build-gate` |
| Static analysis | clang-tidy over the code and the tests | `cmake --build build --target tidy` |
| In a game's own repository | The game's own tests, its size limits and its tuning bake | `ctest` (`PERDIA_TESTS=game`, the default there) |

## ▸ Make a game

One command makes a new game in its own repository, which builds, runs and passes its tests before a line of its own:
```sh
tools/new_game.py "My Game"                     # a game in ../my-game, beside the engine (../perdia-arcade-engine)
cd ../my-game && cmake --preset debug && cmake --build build && ./build/engine/my_game/my_game
```
It starts blank: one shape that moves round an empty field, with the engine's menus round it. What the game becomes, 2D
or projected 3D, is settled in conversation and written into its design document; the new repository carries its own
instructions for an AI coding agent and two helper agents (one builds and tests, one searches).

<p align="center"><img src="docs/media/new-game-title.jpg" alt="The title screen of a game just made by new_game.py, MY GAME in pink neon above the engine's menu" width="640"><br>
<sub><b>A game seconds old:</b> its name on the title, its own save folder, ready to play.</sub></p>

**[docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md)** is the guide: [starting](docs/guide/01-start.md), [the files of a game and a tick](docs/guide/02-files-and-tick.md), [rules and lists](docs/guide/03-rules-and-lists.md), [controls](docs/guide/04-controls-and-settings.md), [screens and HUD](docs/guide/05-screens-and-hud.md), [2D](docs/guide/06-2d-recipes.md) and [3D recipes](docs/guide/07-3d-recipes.md), [testing](docs/guide/08-testing.md), [engine work](docs/guide/09-engine-work.md) and [releases](docs/guide/10-releases.md), with a cookbook for [2D](docs/guide/cookbook-2d.md), [projected 3D](docs/guide/cookbook-projected.md) and [every kind](docs/guide/cookbook-shared.md). Every snippet in the cookbooks is copied from the example games and checked by a test. A game says which engine version it needs; an older engine refuses to configure it.

A taste, copied from the examples: the rules read named numbers from the tuning file, never literals, and effects go into their own pools.
```c
/* arena/game/world.c */
GroundBodyMove world_body_move(float feet)
{
    /* A compound literal with named fields: the ones not named are zero. */
    return (GroundBodyMove){
        .gravity = tune.gravity, .max_fall = tune.fall_speed_max, .max_climb = tune.ground_max_climb, .snap = tune.ground_snap,
        .feet = feet, .min_x = tune.player_edge_margin, .max_x = 1.0e9f,   /* the world starts at x = 0 and has no far end */
    };
}

/* sample/game/world.c */
static void destroy_pod(World *w, Pod *pod)
{
    pod->active = false;
    particles_explosion(&w->particles, pod->pos, POD_SPARK);
    shake_add(&w->shake, tune.trauma_pod, 1.0f);
}
```

## ▸ How it is organised

The engine is in layers (`src/core`, `render`, `render3d`, `physics`, `input`, `audio`, `ui`, `systems`, `states`) and three **parts**, each a source list in
`CMakeLists.txt`, and a part includes only the headers of the parts it needs; a test (`engine.parts`) fails on a file in no
part or an include across the lines.

| Part | What is in it | Needs | Used by |
|---|---|---|---|
| **core** | The App, input, audio, saves, scores, achievements, the screens and the interface, the renderer and its post-effects, both fonts, the job queue, the host runtime | nothing | every game |
| **2d** | Land, blocks, tile maps, generated rooms, flow fields, 2D shots, cameras, parallax, starfields, fog, eye-views, places and people | core | `sample`, `arena`, `rooms` |
| **3d** | Projected views, painter, meshes, clipping, orientation, sky, chase and rig cameras, orbits, speed effects, radar and cockpit | core | `orbit` |

The engine names no game: the words its screens print, the actions, the modes, the sounds and the achievements come from
the game's lists (`game/*.def`), which the engine includes, so a game is compiled together with the engine built for it.
The contract is short: a game supplies a `World` and `world_update(world, input, dt)`, called 60 times a second with a
fixed step, which moves things, **emits events** and never draws, plays a sound, reads a file or allocates; and
`world_draw`, which only reads the world and draws it, blending the last two ticks. The App hands the events to listeners
(sounds, achievements, stats, craft unlocks). All randomness comes from the world's own generator, so the same seed and the
same inputs give the same game, which is what makes a replay a test. The game-free files also build as a library
(`perdia`) for programs that are not games (`core/host.h`), and a fixed job queue (`core/jobs.h`) runs work that splits into
independent pieces on worker threads with the same result at any thread count. [ARCHITECTURE.md](ARCHITECTURE.md) has the layers, the frame, the contract and the diagrams in [docs/diagrams/](docs/diagrams/README.md).

## ▸ Build and run

Linux with a Vulkan GPU is the main path; macOS (Metal) is kept building ([docs/BUILDING_ON_MACOS.md](docs/BUILDING_ON_MACOS.md)). It needs
CMake 3.26 or newer, Ninja, a C17 compiler (GCC or Clang), SDL3, Python 3 and a GLSL compiler (`glslc` or
`glslangValidator`).
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DPERDIA_GAMES=sample;arena;rooms;orbit;labs"   # the default is sample;labs
cmake --build build
ctest --test-dir build                  # the short check
./build/orbit/perdia_orbit              # an example game; also arena, rooms, sample
./build/labs/perdia_labs                # the labs: Tab is the next lab, L the list
```
A Debug build (`-DCMAKE_BUILD_TYPE=Debug`) has ASan and UBSan, the scenes and the snapshot recorder:
```sh
cd build/labs && PERDIA_SCENE=bot PERDIA_LAB=kepler PERDIA_SNAP=/tmp/shot PERDIA_SNAP_AT=4 ./perdia_labs   # one lab alone, one frame saved
PERDIA_NO_DIALOG=1 ./build/orbit/perdia_orbit --check 60                                                   # tests the computer: exit code 0, it runs
```
Building the engine, its tests and its tools, the variables that open a scene without playing it, and measuring:
**[DEVELOPERS.md](DEVELOPERS.md)**. Releases: `tools/release/package.sh` packs a Linux tarball ([docs/guide/10-releases.md](docs/guide/10-releases.md)).

## ▸ Status and roadmap

**Version 1.0** (2026-12-04), the first release of the arcade engine on its own. The four examples, the labs (39) and the
starter build with zero warnings, and the short check passes: 83 tests in a build of all five folders, about 52,000 lines
of commented C in `src/`, no image or sound file in the engine. The code is meant to be read by a learner: every file starts by
saying its job, and a test holds each file to 800 lines and each function to 80.

What is not finished, from [TECH_DEBT.md](TECH_DEBT.md): the gate before a release
(`tools/check_games.sh`, the sanitizer build and clang-tidy) has not been run since the split, and two known failures stand
from it (`orbit.screens_menus`, a recorded hash, and older clang-tidy categories). Limits of the interface are written down
as technical debt: the interface's pass has a frame budget that nothing measures yet, long option pages and lists do not
scroll, a host program cannot drive the interface from a gamepad (a game's own adapter can), and options chosen in a game's
overlay are not saved between runs. No release has been made since the split. The engine is stable: it takes fixes and
small additions, and what each version changes for a game is in [CHANGELOG.md](CHANGELOG.md).

The lit, depth-buffered 3D (shadows, many lights, water, a first-person toolset) is the sibling, **[PerDia Engine](https://github.com/frebbs/PerDia-Engine)**, a separate
project with its own versions; the two share no code except the core they both started from, which each keeps its own copy of.

## ▸ Licence and credits

Code: MIT ([LICENSE](LICENSE)). Third-party code and the font: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) (Inter, in
`assets/fonts/`, is under the SIL Open Font License 1.1). Everything pictured here is drawn by the engine from vector
shapes, with no image files. The engine is built by a human director and AI coding agents; [CLAUDE.md](CLAUDE.md) holds the working rules.
