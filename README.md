<h1 align="center">PerDia Arcade Engine</h1>

<p align="center"><b>A C17 engine for neon arcade games in 2D and projected 3D, drawn entirely as glowing vectors.</b></p>

<p align="center">
  <img src="docs/media/arcade-showreel.webp" alt="A reel of the engine at work: the arena's neon hills with walkers and flyers, PerDia Orbit's dive through a station's dock and a fight by its ring, the Kepler lab's orbits, the people lab's town, and the arena through the CRT filter" width="800"><br>
  <sub>Drawn live, with no image files: the Arena example, PerDia Orbit, two labs, and the arena again through the CRT filter.</sub>
</p>

<p align="center"><sub>C17 &middot; SDL3 &middot; SDL_GPU on Vulkan &middot; Linux first, macOS kept building &middot; MIT &middot; version 1.0</sub></p>

<p align="center">
  <a href="docs/MAKING_A_GAME.md"><b>Make a game</b></a> &middot;
  <a href="docs/guide/cookbook-2d.md">2D cookbook</a> &middot;
  <a href="docs/guide/cookbook-projected.md">Projected 3D cookbook</a> &middot;
  <a href="docs/reference/README.md">API reference</a> &middot;
  <a href="labs/README.md">Labs</a> &middot;
  <a href="DEVELOPERS.md">For developers</a> &middot;
  <a href="CHANGELOG.md">Changelog</a>
</p>

---

## What it is

PerDia Arcade Engine makes arcade games that are drawn, not painted. Every shape is a line, a fill or a glow sent through
one 2D batch and bloomed in HDR. It covers two kinds of game:

- **2D**: a fixed shooter's field, a side view with gravity, top-down rooms and mazes.
- **Projected 3D**: real perspective, with every point projected on the CPU and sorted far to near (no depth buffer), giving
  glowing edges over dark faces in the style of the vector arcades, and cameras that roll every way up.

A game is a folder of C files and a few lists. The engine owns the window, renderer, sound, menus, settings, saves, high
scores, achievements, an attract-mode demo and the test runner, so a new game plays, saves and tests itself before it
has any art.

**Who it is for:** programmers who want a small, readable, code-first engine for arcade-style games in plain C, without
an editor or a scripting language. The code is also written to be learnt from: every file opens with a comment saying what
it does, and comments explain ownership, lifetimes and pointers for a reader with basic C.

## What it can do

<table>
  <tr>
    <td width="50%"><img src="docs/media/orbit-fight.webp" alt="PerDia Orbit: a fighter over a blue wireframe ring station and a purple gas giant, raiders closing in, a lock bracket on one, then an explosion on the hull"><br>
      <sub><b>Projected 3D combat</b> (PerDia Orbit): collisions, a target lock, a radar and a weapon rack, all through the 2D batch.</sub></td>
    <td width="50%"><img src="docs/media/arena-gameplay.webp" alt="The arena: a glowing figure runs over green neon hills firing at an angle, flyers diving from a violet sky"><br>
      <sub><b>A side view</b> (Arena): land generated as the game moves, a following camera, ridges in parallax.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/media/rooms-gameplay.webp" alt="The rooms game: a hero walks the corridors of a generated map, finds a key, opens chests and is chased by crawlers"><br>
      <sub><b>Top-down rooms</b> (Rooms): maps generated from a seed, flow-field path-finding, a minimap.</sub></td>
    <td width="50%"><img src="docs/media/sample-gameplay.webp" alt="The sample game: a small ship along the bottom shooting magenta pods that come down in waves, a combo counter climbing"><br>
      <sub><b>A fixed shooter</b> (Sample): pooled shots and enemies, waves, lives and a combo. The template game.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/media/labs-kepler.webp" alt="The Kepler lab: a sun with planets on elliptical orbits, a probe bending its path in a planet's gravity well"><br>
      <sub><b>Orbits</b> (Kepler lab): bodies placed from the clock alone, so nothing drifts at any time scale.</sub></td>
    <td width="50%"><img src="docs/media/labs-people2d.webp" alt="The people lab: a small town where people walk to their schedules on a fast clock, saying short lines at each stop"><br>
      <sub><b>Places and people</b> (People 2D lab): schedules, planned paths round walls, lines said at each stop.</sub></td>
  </tr>
</table>

**Rendering**
- Lines, fills and sprites in one vertex batch, in over-bright neon colours, into a 16-bit float HDR target with 4x MSAA.
- A bloom mip chain, tone mapping and an optional CRT filter (scanlines, colour fringing, vignette).
- The interface drawn after the post-effects at the window's own pixels, so it stays sharp at 4K.
- Two kinds of text: a stroked vector font in three faces, and Inter baked at build time into a signed-distance-field atlas
  (no font file is opened at run time).
- Particles, screen shake, parallax layers and layered starfields.

**2D worlds**
- Height-map land with water and bridges, generated chunk by chunk from a seed; gravity, slopes and solid blocks.
- Generated maps of rooms and corridors, tile-map movement that slides along walls, flow fields for path-finding.
- 2D fog of war with light holes, an eye-view (a 2D world seen as one line of light), convex-polygon collision (SAT).
- Places joined by doors, scheduled townspeople, and routes where far movers are placed by time and near ones steered.

**Projected 3D**
- Perspective and rolling cameras, a painter's queue, meshes as data, near-plane clipping, quaternion orientation.
- Chase cameras and camera rigs (first person, third person, orbit, top-down) with blending; speed effects and shake.
- Kepler orbits, stepped orbital flight, lit spheres with rings, far bodies rescaled to fit, and double-precision positions
  with a floating origin for very large scenes.
- Lead-aimed shots and target lock, small collision functions (balls, boxes, capsules, rays), a radar, a cockpit and a
  weapon rack.

**Game systems and interface**
- Menus, settings, controls rebinding, accessibility options (reduced flashing, colour aid, game speed, auto-fire, HUD size,
  shake amount), high scores, achievements, statistics and save slots.
- An immediate-mode UI toolkit (panels, buttons, sliders, lists) usable with pointer, keys or pad, with looks read from
  text style files; screens defined as tables of parts a game can move and restyle.
- Dialogue and cut-scenes from a small text script format, and a journal with tabs.
- Sound effects synthesised at start-up from a line of numbers each (no sound files needed); Ogg Vorbis music decoded on a
  worker thread.

**Testing and tooling**
- A deterministic world: the same seed and inputs give the same game, so a replayed bot run is a test.
- A collecting renderer so tests can check what drawing code draws with no GPU.
- A performance overlay (F12) and a benchmark mode (`PERDIA_BENCH=1`).
- `tools/new_game.py` makes a new game's repository from a blank starter, ready to build and test.
- `tools/capture_media.py` recorded every picture on this page from shots files in `docs/media/`.

On the reference machine ([docs/HARDWARE.md](docs/HARDWARE.md)), in a Release build with vsync off, PerDia Orbit's demo
at 3840 x 2160 averaged 0.47 ms a frame.

## What is in the box

| Folder | What it is |
|---|---|
| `src/` | The engine: about 52,000 lines of commented C in three parts (core, 2d, 3d) |
| `sample/` | 2D fixed shooter: the smallest game and the template |
| `arena/` | 2D side view with generated land |
| `rooms/` | 2D top-down rooms and generated mazes |
| `orbit/` | Projected 3D: a fighter flying round a ring station ([orbit/README.md](orbit/README.md)) |
| `labs/` | One program with 39 small worlds, one per engine feature, to see and test each alone |
| `starter/` | A blank game (one shape moving round an empty field) that `tools/new_game.py` copies |
| `docs/` | The guide, cookbooks, a generated API reference page for every public header, and diagrams |

## How it's built

- **Plain C17 and SDL3.** Rendering goes through SDL_GPU on Vulkan (Metal on macOS), with GLSL shaders compiled to SPIR-V.
  The only vendored libraries are stb_image, stb_truetype and stb_vorbis.
- **Code-first.** No editor and no scripting language. A game supplies a `World`, a fixed-step `world_update` that
  emits events and never draws, plays sounds, reads files or allocates, and a `world_draw` that only reads the world.
- **Fixed memory, noted ownership.** Pools with `active` flags, no allocation in the game loop.
- **Checked structure.** Every source file belongs to one part and includes only the parts it needs; files are held to
  800 lines and functions to 80; the docs' links and code snippets are checked by tests. Every engine feature comes with
  a lab and a test.
- **Built AI-first.** The engine is written with Claude Code agents, directed and reviewed by the author.
  [CLAUDE.md](CLAUDE.md) holds the working rules the agents follow, and [.claude/agents/](.claude/agents/) holds three
  helper subagents (one builds and tests, one searches, one checks the documentation). Games made with
  `tools/new_game.py` get their own copy of this set-up.

The layers, the frame and the contract between engine and game are described in [ARCHITECTURE.md](ARCHITECTURE.md).

## Quick start

Linux with a Vulkan GPU is the main path. You need CMake 3.26 or newer, Ninja, GCC or Clang, SDL3, Python 3, and `glslc`
or `glslangValidator`. For macOS, see [docs/BUILDING_ON_MACOS.md](docs/BUILDING_ON_MACOS.md).

```sh
git clone https://github.com/frebbs/PerDia-Arcade-Engine.git perdia-arcade-engine
cd perdia-arcade-engine
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DPERDIA_GAMES=sample;arena;rooms;orbit;labs"   # default: sample;labs
cmake --build build
ctest --test-dir build                  # the short check
./build/orbit/perdia_orbit              # an example game; also arena, rooms, sample
./build/labs/perdia_labs                # the labs: Tab is the next lab, L the list
```

To start your own game beside the engine:

```sh
tools/new_game.py "My Game"             # makes ../my-game
cd ../my-game && cmake --preset debug && cmake --build build && ./build/engine/my_game/my_game
```

Then follow [docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md). Building, testing and debugging the engine itself is in
[DEVELOPERS.md](DEVELOPERS.md).

## Status

**Version 1.0** (2026-12-04), the first version of the arcade engine as its own project, split from the earlier PerDia
Engine ([MIGRATION.md](MIGRATION.md)). The examples, the 39 labs and the starter build with zero warnings and the short
check passes. The engine is considered stable for what it covers and now takes fixes and small additions.

Not yet done, honestly stated:
- Linux (Vulkan, AMD) is the only platform tested regularly. macOS builds; Windows and the Steam Deck are possible
  through SDL3 but untested.
- The full release gate (all games with sanitizers, clang-tidy) has not been run since the split, and no binary release
  has been made since.
- Interface limits: long option pages and lists do not scroll, the interface pass has a time budget that is not yet
  measured, and a host program cannot drive the interface from a gamepad.

Known shortcuts are listed in [TECH_DEBT.md](TECH_DEBT.md); design decisions are in [PLAN.md](PLAN.md).

## Related

[PerDia Engine](https://github.com/frebbs/PerDia-Engine), the sister engine for lit, depth-buffered 3D (first-person games
and worlds seen from inside) &middot; [perdia.co.uk](https://perdia.co.uk), the author's site.

## Licence

Code: [MIT](LICENSE). Third-party code and the Inter font (SIL Open Font License 1.1): [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
