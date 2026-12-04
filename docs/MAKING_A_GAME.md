# Making a game on PerDia Arcade Engine

A guide for a developer, or an AI coding agent, starting a new game on the engine. [ARCHITECTURE.md](../ARCHITECTURE.md) is the
reference for the layout and the contract; [the API reference](reference/README.md) lists every public header of `src/`;
this guide is the route through them. Read `CLAUDE.md` first for the working rules. Games are written in C (C17).

## Choose your kind
The engine makes two kinds of game, 2D and projected 3D; every new game starts from the same blank starter and becomes one of them. They share everything round the play (the screens, input, sound, saves, scores,
achievements, tuning, tests) and differ in how the world is drawn and which parts of `src/` they use.

- **2D**: flat. A fixed shooter's field, a side view with gravity, a top-down map. Neon lines, glows and sprites through
  the 2D batch, with a camera when the world is bigger than the screen. Examples: `sample/`, `arena/`, `rooms/`.
- **3D projected**: perspective drawn through the same 2D batch. Each point is projected on the CPU and everything is
  sorted far to near by the painter (`render3d/painter3d.h`): no depth buffer. The neon-vector look: glowing edges over
  dark faces, things in open space seen from outside, every way up if the camera rolls. Example: `orbit/`.

| | 2D | 3D projected |
|---|---|---|
| How it draws | lines, fills and sprites in screen or world units (`render/renderer.h`, `render/neon.h`, `render/camera.h`) | points projected by a `View3` or `View3R`, queued in a `Painter3`, drawn far to near into the 2D batch, clipped at the near plane |
| What it costs | the least: no sorting, no 3D maths | CPU time per point and a sort each frame; the batch holds 65536 vertices (`renderer_stats`); overlapping solids seen from inside sort wrongly |
| Layers and headers | `render/`, `physics/` 2D (`ground.h`, `landgen.h`, `blocks.h`, `tilemap.h`, `mapgen.h`, `flow.h`), `ui/hud.h`, `tilemap_minimap.h` | `render3d/` (`view3d.h`, `orient3d.h`, `painter3d.h`, `mesh3d.h`, `clip3d.h`, `particle3d.h`, `sky3d.h`, `chase3d.h`, `landdraw.h`, `speedfx3d.h`), `physics/collide3d.h`, `aim3d.h`, `heightmap.h`, `scatter.h`, `ui/radar.h`, `ui/cockpit.h` |
| Example | `sample/`, `arena/`, `rooms/` | `orbit/` |
| Cookbook | [2D](guide/cookbook-2d.md) | [3D projected](guide/cookbook-projected.md) |
| Choose it when | the play is on a plane: shooters, platformers, top-down rooms | craft, rocks and lands in open space; the vector look; flying every way up |

**Sprites and pictures are for 2D games** (decided 2026-11-30, engine 0.32). In a 3D game the
sprite and billboard path is deprecated: draw vector shapes and meshes; a better 3D picture path may come later.
Nothing is removed: `render3d/billboard.h`, `view3_textured_triangle` and the renderer's atlas mode keep
working for the games that use them. A picture in a 3D game's menus and HOW TO PLAY (2D screens) is still fine.

**The HUD and the interface are the same for every kind.** An arcade game keeps `ui/hud.h` and the
bloomed vector font. A world or a 3D game whose picture should stay clear builds its HUD, its options and its help
from the interface's pieces (`ui/ui.h`: panels, readouts, buttons, sliders and lists, used with the pointer, the
keys or a pad), drawn after the post-effects in a real font; labels pinned to things and picking work the same over
the 2D batch and a projected view (`render/uiview.h`). The screens round the game (title, pause,
settings and the rest) are each a table of parts the game may move, restyle and add to (`ui/screen_layout.h`, the
`GAME_SCREEN_LAYOUT` hook). [Screens and
HUD](guide/05-screens-and-hud.md) has "Which HUD to use" and the recipes; camera rigs (first person, third person,
orbit, top) are in [3D recipes](guide/07-3d-recipes.md).

What every kind shares is in [the cookbook for every kind](guide/cookbook-shared.md). The engine as parts (core, 2d, 3d)
is drawn in [the parts](diagrams/parts.md). A lit, depth-buffered 3D engine for walking through worlds is a separate
project, PerDia Arcade Engine.

## Make the game
[`tools/new_game.py`](../tools/new_game.py) makes a new game's repository from [the starter](../starter/): one shape that
moves round an empty field, with the engine's menus, settings, pause, high scores and demo round it. Nothing about the
game is decided yet.
```sh
tools/new_game.py "My Game"      # makes ../my-game beside the engine
```
`--dir DIR` puts it elsewhere (a folder that may already exist; nothing is overwritten). `--id`, `--exe`, `--save-org`
and `--save-app` change the names derived from the title (a warning names any other game on the machine with the same
save names); `--engine PATH` says where the engine is; `--no-git` skips `git init`. Besides the starter's code it writes
`CMakeLists.txt`, `CMakePresets.json`, `.gitignore`, `CLAUDE.md`, `HANDOVER.md`, a README, `CHANGELOG.md`, `DESIGN.md`,
`TECH_DEBT.md`, `ENGINE_CANDIDATES.md` and two Claude Code subagents in `.claude/agents/` (gate-runner: builds and tests,
reports only failures; Explore: searches the game and the engine). The new game builds with `cmake -S . -B build` and
runs as `build/engine/<id>/<exe>`.

**Then the game is shaped in conversation** (decided 2026-12-01): the kind, the player, the world, what makes it hard
and how a run ends are settled one by one and written into the game's `DESIGN.md`; the game is then built from the
starter a piece at a time, its tests passing after each, borrowing from the closest example game and its cookbook. The
new game's `CLAUDE.md` ("Starting the game") says the same to an AI agent working in it. The build model, the steps by
hand and the example games are in [starting a game](guide/01-start.md); the picture is [making a new
game](diagrams/new-game.md).

## Reading routes
**Every kind** starts the same way: [starting a game](guide/01-start.md), [the files of a game and a
tick](guide/02-files-and-tick.md), then the starter's code (a few short files) and [the cookbook for every
kind](guide/cookbook-shared.md). Keep [testing](guide/08-testing.md) at hand from the first day.

- **2D:** [the 2D cookbook](guide/cookbook-2d.md), then [2D recipes](guide/06-2d-recipes.md) for the details; read
  `sample/`, then `arena/` (side view) or `rooms/` (top-down). [The rules, lists and
  numbers](guide/03-rules-and-lists.md), [controls](guide/04-controls-and-settings.md) and [screens and
  HUD](guide/05-screens-and-hud.md) as the game needs them.
- **3D projected:** [the projected cookbook](guide/cookbook-projected.md), then [3D recipes](guide/07-3d-recipes.md) (views,
  meshes, the painter, clipping, lands, sky, a chase camera, a radar); read `orbit/`, from `flight.c` and
  `scene_draw.c`. Mouse-look is in [controls](guide/04-controls-and-settings.md).

Then, for every kind: [when the engine needs something new](guide/09-engine-work.md) and [releasing a
game](guide/10-releases.md).

**To see one engine feature on its own,** run the labs: `labs/` is one program, `perdia_labs`, with a small world for
each engine feature (Tab: the next lab, L: the list). A new engine feature adds its lab there ([an engine feature's
lab](guide/09-engine-work.md#an-engine-features-lab)).

## Diagrams
[The diagrams](diagrams/README.md): [the layers](diagrams/layers.md), [the parts](diagrams/parts.md), [a game and the
engine](diagrams/contract.md), [one tick](diagrams/tick.md), [one frame](diagrams/frame.md), [the drawing
paths](diagrams/drawing-paths.md), [making a new game](diagrams/new-game.md). A diagram is a `mermaid` code block, checked
by `engine.docs` for its structure (a known type, paired quotes and brackets, every `subgraph` closed by `end`); a changed
diagram is also rendered once before it is committed (`npx -y @mermaid-js/mermaid-cli -i diagram.mmd -o diagram.png`)
and looked at.

## The chapters
The guide is in chapters, in `docs/guide/`. The first two are read in order; the cookbooks are tables and code to copy,
one per kind; the other chapters are RECIPES, one paragraph or section each, for one engine feature: what it is, how a
game uses it, a short example and the game that does it. A new engine feature adds its recipe to the chapter it belongs
in (and its title to the list below). `tools/check_docs.py` (ctest `engine.docs`) checks that each row lists its chapter's
titles, that every link resolves, that every snippet marked `<!-- from: path -->` is verbatim in that file, and that every
Mermaid diagram is well formed.

| Chapter | What is in it |
|---|---|
| [Starting a game](guide/01-start.md) | How a game is built; What you get, and what you write; The engine gives you; You write; Vectors first; New functionality goes into the engine; Make the game; The save names; Then the game is shaped in conversation; Inside this repository; One game, several kinds of view; The example games; By hand |
| [The files of a game, and how a tick works](guide/02-files-and-tick.md) | The files of a game; How a tick works |
| [Cookbook: what every game has](guide/cookbook-shared.md) | I want ... (the table); The World and the engine; An event; A sound for an event; The interface's sounds: a set of your own; A tuned number; A lifetime stat; An achievement; Score, extra lives and a combo; Cheats and slowed runs; Actions and keys; A setting of the game's own; The game's names and hooks; The craft the player chooses; HOW TO PLAY; Pictures with a vector fallback; Music; A text file of the game's own; A test of the rules; A Debug scene to look at; A journal kept in the save |
| [Cookbook: a 2D game](guide/cookbook-2d.md) | I want ... (the table); Pools with active flags; Drawing with neon lines, and a picture when there is one; A picture made of parts; Effects and screen shake; A camera that follows; The mouse, and a click to walk; Enemies that find the way; A room from rows of text; A generated map of rooms and corridors; Did a fast shot hit?; Land with gravity; Land generated as the game moves; Crates and platforms from blocks; Broken crates that stay broken; Far hills in parallax; A pool of 2D shots; Cover that is chipped away; Something that spreads; Stars streaming past; Things carried, and a click on them; The HUD on the screen's corners; A 2D frame; A demo bot |
| [Cookbook: a 3D projected game](guide/cookbook-projected.md) | I want ... (the table); The camera; A craft every way up; Meshes as data; Drawing a turned mesh; The painter: far to near; Walls the camera flies through; Effects: sparks, glows and smoke; Fog; Stars and dust; A camera that chases a craft; Screen shake for a 3D eye; Collisions and push-out; Fast shots that never pass through; Shots that lead a moving target; A target lock and its sight; Homing; A radar; A map of the whole world; A land of hills and sea; Drawing the land; Trees and rocks scattered over the land; Weapons with ammo and levels; Things carried; Mouse-look |
| [The rules, the lists and the numbers](guide/03-rules-and-lists.md) | The engine's numbers; The engine's words; A bigger game: its own sounds, music and big pictures; A game in its own repository; A tuned number; An event; A sound for it; A sound struck twice, or a layer that starts late; Score, extra lives and a combo; A lifetime stat; An achievement; An enemy kind; Collected weapons; Keeping score; Marked scores; A craft opened by an achievement; A campaign; A text file of your own; A text file baked into the program; Small shared helpers: use them instead of writing your own; The craft, and what the engine reads of them; How long a save file may grow; Streamed pictures by what is on screen; A one-time step at start-up; The Daily run's day; Save slots: a story's progress; Dialogue, choices and cut-scenes as text |
| [Controls, settings and the mouse](guide/04-controls-and-settings.md) | The mouse wheel; The trackpad: scrolling both ways and pinching; Your own actions and controls; An analog control; The engine's own settings: the frame rate; Your own settings; Mouse-look; Mouse-look between ticks; The mouse; Steering by the pointer's place; Mouse-look switched while running; When the default controls change; RENDER starts on NATIVE; Back closes a screen of the World's own |
| [The screens round the game, and the HUD](guide/05-screens-and-hud.md) | Which HUD to use; The HUD somewhere else; The menus' backdrop of drifting lights; The performance overlay, and lines of your own; The launch screen's lines under a craft; Words on screen; Styled words: weight, slant, a gradient, a shadow; A real font: Inter, sharp at any size; The screens' colours: a theme; Text wrapped in a box; A dialogue box over the scene; A front end for a story: your own title menu; A screen as a table of parts; The layers of a frame; A HUD from the pieces; The contract for values the draw must not write; Shown but not live: a readout; A style of your own, in code or as a text file; Labels pinned to the world, and picking from the HUD; An options and help screen over the world; Key names that follow the bindings; What lies behind a screen: a backdrop in code; Recording with and without the interface |
| [2D recipes: worlds, shots and pictures](guide/06-2d-recipes.md) | Screen shake; Land with gravity; Hills, water, bridges by hand; A world longer than the screen; Land generated as the game moves; An object made of blocks; Changes to a generated world that last; A picture made of parts; Depth behind a side-view world (parallax); How much fits; Something that spreads; More of the world on screen; A top-down world bigger than the screen; Enemies that come round the walls; click to walk; Point and click: look, pick up, use, talk; A room with walls; Did a fast shot hit something?; Shots in 2D; Where will it come down?; Cover that is chipped away; A sky of stars streaming past; A video loop; A picture for something (a sprite); An animated sprite; Something drawn smaller inside a camera (scales that nest); Turned shapes that collide by their shape; A plane seen from inside it: a one-line view; Darkness, fog and lights; A map of the tile map in a HUD corner; Places joined by doors, with a fade between; People who keep a day; a bot that walks to the goal |
| [3D recipes: views, meshes, collisions and lands](guide/07-3d-recipes.md) | A world in 3D perspective; Pictures in a 3D world; A GPU pass of your own: a depth buffer, your own shaders; Things that reach past the camera (first-person views); A thing that banks, loops or tumbles; Things that collide in 3D; Effects in a 3D world; Falling shots that hit; A land of hills, sea and landing pads that wraps round; Fog in a 3D scene; Trees, rocks or ruins scattered over the land; A map of the whole world, and a radar; Homing: turning towards a target; A sky round a 3D view; A camera that chases a craft; Camera rigs: first person, third person, orbit and top, switched with a blend; A world bigger than a float holds; Orbits from the clock, and gravity wells; Orbits flown by hand: a body stepped under a planet's gravity; Planets: lit spheres and their rings; A tilted map, and picking with the pointer; Traffic on routes: far movers by time, near ones steered; Speed: a wider view and a jump tunnel; Planets and moons at the scale of a solar system; A cockpit round the eye: a canopy frame and dash gauges |
| [Testing, looking and measuring](guide/08-testing.md) | Test it, and look at it; Testing what your drawing code draws; A screen changed, and proven unchanged for everyone else; Measure the game; Is it the CPU or the GPU?; What does the bloom cost?; Memory: the GPU ledger, churn and leaks; Soak: does anything grow?; Done means |
| [When the engine needs something new, and moving to a newer engine](guide/09-engine-work.md) | When the engine needs something new; Put each new file in one part; Keep it away from the game's headers where it can be; The contract may change; keep no shim; An engine feature's lab; A lab that makes GPU objects of its own; A lab with an interface, a baked file, or something to release when it is left; A program that is not a game: a host; Moving a game to a newer engine |
| [Releasing a game, and its README](guide/10-releases.md) | Releasing a game for Linux; The README and its media |

[CHANGELOG.md](../CHANGELOG.md) says what each engine version changes for a game.
