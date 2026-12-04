# Migration: one engine into two (done 2026-12-04)

PerDia Engine 0.62 was one repository with two halves: the 2D and projected 3D arcade engine, and the lit 3D part. The
split was decided 2026-12-04 (way B of the plan written on 2026-12-03: freeze and fork) and is done:

- **PerDia Arcade Engine 1.0** (this repository) is a clone of PerDia Engine at tag `split-base` (0.62) with the lit
  part taken out: the `fps` source list, `halls/`, the lit labs, the generator and viewer hosts, the lit guides and their
  tests and media. It keeps core, the 2d part, the 3d part (projected: `render3d/` views, painter, meshes, orientation,
  sky, rigs, orbits), the games `sample`, `arena`, `rooms` and `orbit`, the starter and the labs. CHANGELOG.md's 1.0 entry
  lists what is in and what was removed.
- **PerDia Engine** is the lit 3D sibling, its own repository and version line. Nothing here depends on it.

## What stayed the same
The `PERDIA_` and `perdia_` prefixes of macros, symbols and CMake variables, the programs' names, the save folders a game
chooses itself (`game_info.h`), the contract between engine and game, the starter and `tools/new_game.py`. A game that
needs this engine names `PERDIA_GAME_NEEDS_ENGINE` (any number up to 1.0) and finds the engine in `../perdia-arcade-engine`
or where `-DPERDIA_ENGINE_DIR=` says.

## What differs
- The project is named PerDia Arcade Engine, version 1.0 (`project(PerDiaArcadeEngine VERSION 1.0)`).
- `engine.parts` knows three parts (core, 2d, 3d); `PERDIA_ENGINE_PART_FPS` is gone.
- The benchmark keeps `PERDIA_BENCH_SKIP=bloom`; `PERDIA_BENCH_PARTS` and the depth pass's lines are gone.
- A game built on the lit part must stay on PerDia Engine.

## The core exists twice
The shared core (the App, input, audio, saves, the interface, the 2D renderer, fonts) is a copy in each engine and may
drift. For a while a fix found in one is offered to the other by hand; after that they are simply different projects.
