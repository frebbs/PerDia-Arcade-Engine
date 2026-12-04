# Starting a game

Part of the guide to making a game on PerDia Arcade Engine: [the contents](../MAKING_A_GAME.md). This chapter is for every kind of
game (2D or 3D projected): how a game and the engine are built together, what the engine gives and what a game
writes, and how a new game is made, by [`tools/new_game.py`](../../tools/new_game.py) from the starter. [ARCHITECTURE.md](../../ARCHITECTURE.md) is
the reference for the layout and the contract; this guide is the route through it. Read `CLAUDE.md` first for the
working rules. The picture of it all is in [the diagrams](../diagrams/README.md).

## How a game is built
A game does not link a ready-made engine library. **The engine is compiled together with each game**, because the
game supplies its lists (its actions, events, sounds, stats, numbers, names) as header files that the engine's own source
files `#include`:

- A game folder holds `game.cmake` (its id, its executable's name, its source files, its tests), `game/` (its code and
  its lists, such as `game/events.def` and `game/tuning_list.h`), `data/` (`tuning.cfg`, `achievements.txt`) and
  `tests/`.
- The engine's `CMakeLists.txt` builds, for each folder named in `PERDIA_GAMES`, a library `perdia_core_<id>` from every
  engine source plus the game's sources, with the include path `src`, then the build folder's `<id>/lists`, then the
  game's folder. So `#include "game/events.def"` in an engine file finds the game's list. The four OPTIONAL lists
  (`game/sfx.def`, `music.def`, `actions.def`, `settings.def`) are found in `<id>/lists/game/` first: one-line wrappers
  CMake writes, each including the game's list if it has one and the engine's default in `src/defaults/game/` if not.
  Adding or removing one of them needs no fresh build folder: the next build configures again, rewrites the wrapper
  and compiles what included it (`engine.optional_lists` tests it).
- `data/tuning.cfg` is checked against `game/tuning_list.h` and baked into a generated header at build time, so a
  Release build plays exactly what the file says.
- Each game gets its own executable, its own run of the engine's tests built with its lists (the 13 that read a game's own lists, hooks or data for every
  game; the rest once, with the first game of the build), and
  everything it needs at run time in `<build>/<id>/`.
- A game in its own repository has a `CMakeLists.txt` of a few lines that sets `PERDIA_GAMES` to its own folder and calls
  `add_subdirectory(<the engine's folder> engine)`: its programs land in `build/engine/<id>/`. Inside this repository, a
  game folder is simply named in `-DPERDIA_GAMES=`.

The consequence: a game changes only its own folder, and moving to a newer engine is rebuilding against it
([engine work](09-engine-work.md)).

## What you get, and what you write
**The engine gives you** (in `src/`, never edited for one game's sake):
- a window, a GPU renderer with HDR bloom and a CRT filter, a vector font, neon lines, sprites, a particle pool;
- keyboard, gamepad and mouse input with rebinding, a game's own actions and axes, mouse-look;
- a sound mixer, a synth for effects, music with a loader thread;
- every screen round the game: title, launch (mode, difficulty, craft), pause, settings, accessibility, controls, achievements and
  stats, high-score tables with name entry, how to play, an attract-mode demo;
- save files, score tables, data-driven achievements, lifetime stats, a tuning file baked into the build, the run's rules
  (score, extra lives, combo: `systems/run.h`);
- 2D world building: land with gravity, hills, water and bridges (`physics/ground.h`), land generated as the game moves
  (`physics/landgen.h`), solid blocks to make objects from (`physics/blocks.h`), rooms of cells (`physics/tilemap.h`),
  generated maps and flow fields (`physics/mapgen.h`, `physics/flow.h`);
- a camera for worlds bigger than the screen (`render/camera.h`), pictures made of basic parts (`render/shape.h`), and a
  HUD placed by anchors (`ui/hud.h`);
- an interface of pieces for a world or a 3D game (`ui/ui.h`: panels, readouts, buttons, sliders and lists, drawn
  after the bloom in a real font, used with the pointer, the keys or a pad), with labels pinned to things in the
  world, an options and help overlay, and a choice of what a recording takes ([screens and HUD](05-screens-and-hud.md));
- 3D drawn in perspective through the 2D batch (`render3d/`: cameras, meshes, the painter's sorting, clipping, lands,
  sky, a radar);
- headless tests, a snapshot tool to look at the running game, size limits and static analysis.

**You write** a game folder: the rules of play (the World), how it is drawn, its lists and its numbers.

**Vectors first.** The engine and its example games ship with vector shapes and simple animation only: no image files. Art is a
game's own business, added while the game is being built: every thing keeps its vector shape as the fallback, and a picture
replaces it once its file exists ("A picture for something (a sprite)" in [2D recipes](06-2d-recipes.md)). So a game is playable from its first day and never blocked on art.

**New functionality goes into the engine**, not into one game's folder, whenever another game could use it ([engine work](09-engine-work.md)). That is
what lets a game move to a newer engine and gain what was added since; [CHANGELOG.md](../../CHANGELOG.md) says what each version
changes for a game.

## Make the game
[`tools/new_game.py`](../../tools/new_game.py) makes a new game's repository from [the starter](../../starter/): one
shape that moves round an empty field, with the engine's menus, settings, pause, high scores and demo round it, every
engine call named so it can be looked up. Nothing about the game is decided in it (decided 2026-12-01: one blank
starter, replacing three, one per kind).
```sh
tools/new_game.py "My Game"      # a new repository beside the engine: ../my-game
```
Its options: the title, and optionally `--dir DIR` (default: `../<id with - for _>` beside the engine; a folder that
may already exist; nothing is ever overwritten), `--id`, `--exe`, `--save-org`, `--save-app` (derived from the title
when left out), `--engine PATH` (where the engine is, for the new `CMakeLists.txt`) and `--no-git`. It writes the
starter's code with the new names in every place they mean the game, plus `CMakeLists.txt`, `CMakePresets.json`,
`.gitignore`, `CLAUDE.md`, `HANDOVER.md`, a README, `CHANGELOG.md`, `DESIGN.md`, `TECH_DEBT.md`,
`ENGINE_CANDIDATES.md` and the Claude Code subagents (`.claude/agents/`: gate-runner and Explore), and runs `git init`
unless told not to. Then, in the new folder:
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/engine/<id>/<exe>
```
**The save names.** `--save-org` and `--save-app` are the two folders the game's settings, scores and unlocks go in
(`~/.local/share/<org>/<app>/`, written to `GAME_SAVE_ORG` and `GAME_SAVE_APP` in `game/game_info.h`). Left out, they
are the id without `_` and the id with `-` for `_` (`my_game`: `mygame/my-game`). Choose them before anyone plays:
changing them later hides the players' saves. The starter's own pair is refused, and the script warns (and still makes
the game) when another game on the machine already uses the pair it was given: a `game/game_info.h` with the same two
names in a folder beside the new one, beside the engine or in it, or a save folder of that name that exists already.
A game elsewhere on the disk is not found, so a name of the maker's own (`--save-org mystudio`) is the safer choice.
```sh
tools/new_game.py "My Game" --save-org mystudio --save-app my-game
```

**Then the game is shaped in conversation.** The kind (2D or 3D projected: [the
contents](../MAKING_A_GAME.md#choose-your-kind) compares them), the player, the world, what makes it hard and how a run
ends are settled one by one and written into `DESIGN.md`. The game grows from the starter a piece at a time, its tests
passing after each: `game/world.c` takes the rules, `game/world_draw.c` the drawing, a new list in `game/` the game's
own events, sounds or stats. The cookbook of the kind ([2D](cookbook-2d.md), [projected](cookbook-projected.md),
[every kind](cookbook-shared.md)) says which engine piece does each next thing, with real
code to copy, and the closest example game (below) shows it whole.

**Inside this repository.** A game can also live here while the engine grows with it: copy the starter or an example
folder by hand and follow "By hand" below.

## One game, several kinds of view
The two kinds are **starting points, not limits**. The kind a game is settled on chooses which cookbook and example it
reads first; it does not choose what the game can call. The engine compiles all three parts (core, 2d
and 3d) into every game (`PERDIA_ENGINE_SOURCES` in `CMakeLists.txt`; the linker leaves out what a game never calls), so a
2D game may draw one scene in perspective, and a projected game may have a flat map or a side-view room. A game that
moves between a flat world, a line and a world in perspective is one game with one World, not three games.

How such a game is put together:
- **One World, a mode per scene.** The World keeps which view is open (an enum) and the state of each, either side by
  side or, when only one is alive at a time, in a `union` of fixed size (one member per mode, as big as the biggest,
  no malloc). `world_update` hands the tick to the open mode's update; changing mode is a rule like any other (a
  door, a portal, a key), happens in the World, and emits an event so the engine plays its sound. Every mode stays a
  pure function of the seed and the input, so the tests replay a run through every view.
- **Each mode draws with its own camera.** `world_draw` switches on the mode, and each draws into the same `Renderer`:
  a flat mode in screen units or through a 2D `Camera` (`render/camera.h`: `camera_begin`, then the world's units,
  `camera_end`); a projected mode through a `View3` or `View3R` of its own (`render3d/view3d.h`,
  `render3d/orient3d.h`), made for that frame from the World and queued in a `Painter3` or drawn as meshes. The two
  never share a camera, and the HUD is drawn last, in screen units, whatever the mode.
- **The input stays one.** `game/actions.def` lists every action of every mode; each mode reads the ones it needs
  (MOVE as walking in a flat room, as turning in perspective). The player rebinds them once, in one controls screen.
  `GAME_MOUSE_LOOK` is one switch for the whole game: it captures the pointer whenever the game is played. A game
  that wants mouse-look in one mode and a free pointer in another names `GAME_MOUSE_LOOK_ON` instead, a function of
  the World asked every tick of play, which answers true in the mouse-look mode only
  ([controls and settings](04-controls-and-settings.md), "Mouse-look switched while running"; the labs answer per
  lab).
- **The save stays one.** `game/game_info.h` names one save folder; the settings, bindings, scores, stats and
  achievements belong to the game, not to a view. Progress through the modes (which ones the player has reached) is
  World data, saved the way the game saves anything of its own ([rules and lists](03-rules-and-lists.md)).

The worked example is the labs program: [`labs/game/world.c`](../../labs/game/world.c) keeps the open lab (`LabId`)
and its state in one `LabState` union ([`labs/game/lab.h`](../../labs/game/lab.h)), hands each tick to it and changes
lab on a key, with an event; [`labs/game/scene_draw.c`](../../labs/game/scene_draw.c) draws the open lab, then the
header strip in screen units over it. Each `labs/game/lab_*.c` is one mode with its own start, update, draw and bot, and
[`labs/game/lab_hello.c`](../../labs/game/lab_hello.c) draws a flat square in screen units and a cube through a
`View3` in the same frame.

## The example games
Four games live in this repository; each is small, fully commented and tested. They are the next thing to read after the
starter. Beside them, `labs/` (the program `perdia_labs`) is no game: a small world for each engine feature, to see one
feature alone ([an engine feature's lab](09-engine-work.md#an-engine-features-lab)).

| Folder | Kind | Shows |
|---|---|---|
| `sample/` | **2D, fixed shooter**: a ship along the bottom, things coming down the screen | pools of shots and enemies, waves, lives, a combo, the whole contract in its smallest form |
| `arena/` | **2D, side view with gravity, scrolling**: a figure that walks, jumps and shoots through a world generated as he goes | a camera, generated land (hills, plateaus, pools, bridges), objects from blocks (crates, platforms) and shapes (trees), mouse aiming, a HUD placed by anchors, two enemy kinds, pickups; split into `world.c`, `world_enemies.c`, `world_objects.c` |
| `rooms/` | **2D, top-down**: hand-made rooms one screen big (CLASSIC), or a generated map of rooms and corridors several screens big (ENDLESS, DAILY) | `physics/tilemap.h`, `physics/mapgen.h`, a camera, enemies that find the way (`physics/flow.h`), the mouse (turn, click to walk, fire), chests as cells the game changes |
| `orbit/` | **3D projected, every way up**: a fighter with yaw, pitch and roll round a ring station | the rolling camera and near-plane clipping (flying through the station's dock), oriented meshes with back-face culling, quaternions, 3D collisions and swept shots, aim3d (leading shots, a target lock), the weapon rack and the mouse wheel, analog triggers, a spreading swarm on a torus, the inventory (cells), speech (the station's radio), HUD anchors, a radar, its own actions and settings, a 3D menu backdrop; split into `flight.c`, `station.c`, `foes.c`, `rocks.c`, `arms.c`, `loot.c`, `scene_draw.c`, `hud_draw.c`, `sky.c` |

## By hand
Without the script (a game inside this repository, or a copy of an example rather than the starter):
1. Copy the starter or example folder and rename it (`cp -r starter mygame`). It can live in this repository while
   the engine grows with it, or beside it in its own repository.
2. In `mygame/game.cmake` set `PERDIA_GAME_ID` (a short id: its build folder and test prefix), `PERDIA_GAME_EXE`, and rename the test in
   `PERDIA_GAME_TESTS` (and the file `tests/test_<name>.c`). `PERDIA_GAME_NEEDS_ENGINE` is the engine version the game needs (a newer one than the engine's stops the configure, naming the engine's folder).
3. In `mygame/game/game_info.h` set the names. **`GAME_SAVE_ORG` and `GAME_SAVE_APP` must be the game's own**: two games with the
   same names overwrite each other's saves.
4. Build it: `cmake -S . -B build -G Ninja -DPERDIA_GAMES="sample;mygame"`, then `cmake --build build`. It runs as
   `./build/<id>/<exe>`; its tests are `ctest --test-dir build -R <id>`.

Keep `sample` first in `PERDIA_GAMES`: the engine's own tests are built with the first game, so a change that breaks the engine shows at once. A game in
its own repository needs the few-line `CMakeLists.txt` described in [rules and lists](03-rules-and-lists.md), "A game in
its own repository".
