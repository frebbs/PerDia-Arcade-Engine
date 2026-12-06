# CLAUDE.md: PerDia Arcade Engine

Guidance for Claude (and anyone else) working in this repository.

## Project
**PerDia Arcade Engine** (version 1.0, from 2026-12-04): an engine for 2D and projected 3D arcade games, in **C17 + SDL3**
(SDL_GPU: Vulkan on Linux, Metal on macOS), built with CMake. It is the 2D (flat) and the projected 3D (perspective drawn
through the 2D batch) half of what was PerDia Engine up to 0.62; the lit, depth-buffered 3D is the separate PerDia Engine
and is not in this repository (decided 2026-12-04, [PLAN.md](PLAN.md), [MIGRATION.md](MIGRATION.md)). The IDE is **CLion**. The code
doubles as a way to learn C memory and pointers: comments are written for a reader with basic C experience.
**Status: the engine's version is the `VERSION` argument of `project()` in CMakeLists.txt (CHANGELOG.md says what each version changed, newest first; the history before the split is at its end).** The engine is stable: it takes fixes and small additions.
**Layout:** the engine (`src/`) names no game and takes the words its screens print from the game (`core/words.h`, the `.def` lists; the `engine.words` test checks); a game is its own folder, and CMake builds the engine once with each folder in `PERDIA_GAMES`: `sample/` (a fixed shooter, the tested template; with `labs/`, the two folders a default build makes), `arena/` (side view with gravity), `rooms/` (top-down rooms), `orbit/` (projected 3D: a fighter with yaw, pitch and roll round a ring station, the engine's 3D example), `labs/` (no game: one program, `perdia_labs`, with a small world for each engine feature, to see, play and test it alone), and one **starter** (`starter/`: one shape that moves round an empty field, nothing decided), which `tools/new_game.py "My Game"` copies into a new game's repository, with the Claude Code subagents; what the game becomes, 2D or projected 3D, is settled in conversation and written into its DESIGN.md (`engine.new_game` tests it). **Starting or changing a game: follow [docs/MAKING_A_GAME.md](docs/MAKING_A_GAME.md)** (the contents; the chapters are in `docs/guide/`) and keep it current. Read [ARCHITECTURE.md](ARCHITECTURE.md) before moving code between the layers or the parts.

## Hardware
Work is done on a Linux workstation with an AMD GPU on Vulkan ([docs/HARDWARE.md](docs/HARDWARE.md)); a cold build takes a few seconds. macOS (Metal) is kept building ([docs/BUILDING_ON_MACOS.md](docs/BUILDING_ON_MACOS.md)) but is not the main path.

## Working rules
- **The engine ships vectors and basic logic only.** No image, music or other art files in this repository's games: art is a game's own business while it is being built. Every thing drawn has a vector shape; a picture is an optional line in the game's `art.def`.
- **New functionality goes into the engine** (`src/`) whenever another game could use it, so a game gains it by moving to a newer build. **The contract may change** (decided 2026-11-30): no compatibility shims, no old function names or flags kept for old behaviour; change what is wrong and delete the old path. A change that alters what a game supplies or calls gets one line in CHANGELOG.md's migration notes (what an older game does to build on it) and changes the example games and the starter in the same branch. **Only a merge to `main` raises `VERSION`** (the `VERSION` argument of `project()` in CMakeLists.txt)**:** on a branch, the CHANGELOG entry goes under `## Unreleased` and the merge gives it its number (PLAN.md).
- **Features are added on purpose:** when the sample game or a new game needs one, with a test and a line in ARCHITECTURE.md. Code-first: no editor, no scripting language.
- **Every new engine feature comes with a lab** (decided 2026-12-01): a small world in `labs/` where it can be seen, played and tested without a game. Two files of its own (`labs/game/lab_<name>.h` / `.c`, copied from `lab_hello`) and one line in each of `labs/game/labs.def`, `labs/game/lab_headers.h` and `labs/game.cmake`; `labs.labs` then plays, replays and draws it (the recipe: docs/guide/09-engine-work.md, "An engine feature's lab").
- **The test bed is the engine's own** (decided 2026-12-02): new functionality is tried in a lab and in the examples; games built on the engine are throwaway and live in their own repositories. `tools/check_games.sh` (the engine, the examples and the starter as it is and as a generated game, with ASan) is the gate before a RELEASE, not a step of every change. Keep the starter blank: it decides nothing a conversation about a new game should decide.
- **Comment for a learner:** every file starts with a block saying its job; explain ownership, lifetimes, `const`, `sizeof`, arrays vs pointers.
- **Every file in `src/` belongs to one part** (core, 2d or 3d: the `PERDIA_ENGINE_PART_*` lists in CMakeLists.txt); a new file goes in one list, and includes follow the parts (`engine.parts`, ARCHITECTURE.md "Parts").
- Size limits (enforced by a test): a `src/` or game file (`.c` or `.h`) at most 800 lines, a test file 1200, a function 80.
- A change is **done** when the short check passes, once, when its code is finished (decided 2026-12-02): the build has zero warnings and `ctest` passes. The short check is the default build: `sample` and `labs`, `PERDIA_TESTS=engine` (decided 2026-12-03); the other examples, the starter and the slow checks are the gate's (`PERDIA_TESTS=full`). In a game's own repository `ctest` runs the game's own tests only. Not part of a change: sanitizer builds, clang-tidy, soak runs, replay fingerprints and `tools/check_games.sh`; they are run when asked for, or before a release. Do not build and test over and over while a change is being written.

## What goes in the repository
Everything tracked is written to be read by the public: code, comments and documents are **impersonal**. No records of
conversations between people or with an AI agent, no "who asked for what", no private circumstances. State decisions and
their reasons as facts ("Decided 2026-11-28: ..."). Session notes that are not meant for the public stay out of the repository
(a gitignored `NOTES.local.md`).

## Documentation
**With every change** (decided 2026-12-02; before, every document was kept up with every change, and the documents cost as much as the code): the header comments (every public header opens with its job, pattern, ownership and an ` * Example (from <file>):`; every public function and type has a comment directly above it; behaviour kept on purpose says "On purpose:"), docs/reference/ (a page per public header, made by `tools/api_index.py --write`; the `engine.api_reference` test fails when a page differs from its header), one CHANGELOG.md entry (what the version changes for a game, with its migration line), and whatever the `engine.docs` test checks (the cookbooks' snippets are verbatim copies marked `<!-- from: path -->`).
**At a milestone, not before:** ARCHITECTURE.md, docs/MAKING_A_GAME.md and the chapters in docs/guide/, the starter and `tools/new_game/`, TECH_DEBT.md, README.md (to [docs/README_STANDARD.md](docs/README_STANDARD.md), with fresh pictures: `tools/capture_media.py docs/media/shots-<game>.cfg <program>`) and PLAN.md (decisions are written when they are made).

## The maintainer's review (important)
The maintainer plays the builds and looks for bugs during the work and at its end; what is found is fixed on a new
branch. In any document, never describe merged work as untried, unfinished or waiting for a look.

## Git workflow
- **Never work on `main` directly.** Each milestone or feature gets its own branch (`feature/k1-import`, ...).
- **A branch that passes the short check and whose diff was read is merged to `main` at once** (decided 2026-12-02; no go-ahead is waited for). The merge raises `VERSION` when a game could notice the change, writes the CHANGELOG entry, and deletes the branch and its worktree; open branches are then rebased.
- Commit messages end with the Co-Authored-By attribution line.
- Remote: `origin`, a private GitLab project. Never add a GitHub remote here. Don't push anywhere unless asked.

## Subagents (Claude Code)
`.claude/agents/` holds three subagents for a session started in this folder: **gate-runner** (Haiku: builds, runs
ctest and reports only failures, verbatim), **Explore** (Sonnet: read-only searches) and **docs-checker** (Sonnet: lists
stale documents). They report and never edit. Use them when they save time, not as a step of every change.

**Work in parallel (decided 2026-12-02):** independent changes are built at once, each by an agent on its own branch in
its own worktree (`git worktree add ../wt/<name> -b feature/<name>`, its own build folder inside it). Design, the
engine's seams (the App, the renderer's internals) and the reading of every diff stay in the main session, which also
does every merge. So that parallel branches merge without conflicts, **a branch does not edit CHANGELOG.md
or `VERSION`**: it hands its CHANGELOG entry over in its report and the merge writes it. Builds are cheap on the workstation.

## Assets
Generated with a local ComfyUI (the tools find it through `COMFYUI_DIR`); the pipeline and the rules about recording every prompt and seed and pinning every model's licence come from the two games the engine grew from (K4), Neon Thicket and Neon Bulwark, both now archived ([Neon-Thicket](https://github.com/frebbs/Neon-Thicket), [Neon-Bulwark](https://github.com/frebbs/Neon-Bulwark)).

## Build and run
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug   # sample and labs; "-DPERDIA_GAMES=sample;labs;arena" adds an example
cmake --build build
./build/arena/perdia_arena                      # (when built) also ./build/sample/perdia_sample, ./build/rooms/perdia_rooms, ./build/orbit/perdia_orbit and ./build/labs/perdia_labs; no art ships: vectors, and a log of the missing files
ctest --test-dir build --output-on-failure    # the short check (PERDIA_TESTS=engine, the default here): the engine's tests built once with the first game of PERDIA_GAMES, the quick checks of the repository (engine.docs, .api_reference, .parts, .words, .tuning_*, ...) and each folder's own tests; PERDIA_TESTS=full (the gate, a release) adds the per-game engine tests for every other game and the slow checks. A game's own repository defaults to PERDIA_TESTS=game: its own tests only
cd build/arena && PERDIA_SCENE=bot PERDIA_SNAP=/tmp/shot PERDIA_SNAP_AT=4,12 ./perdia_arena   # Debug: the bot plays, two frames saved (core/snap.h); such a run reads no input and writes no player files
cd build/labs && PERDIA_SCENE=bot PERDIA_LAB=hello PERDIA_SNAP=/tmp/shot PERDIA_SNAP_AT=2,6 ./perdia_labs   # one lab alone (PERDIA_LAB=list: the list); a saved frame takes the scene alone: PERDIA_SNAP_HUD=ui adds what is drawn in the interface's layer (core/snap.h)
cmake --build build --target tidy             # clang-tidy, must print no warnings
tools/capture_media.py docs/media/shots-orbit.cfg build/orbit/perdia_orbit   # the README's pictures and clips (docs/README_STANDARD.md; -DPERDIA_MEDIA=ON keeps them in a Release build)
tools/check_games.sh <build> [<before>]       # the engine change gate: the engine's tests and the examples, the starter as it is and as a generated game in one build, one ctest (PERDIA_CHECK_GAMES adds an outside game; its replay fingerprints compared with <before>)
```
Debug builds use ASan + UBSan on Linux (off by default on macOS; `-DPERDIA_SANITIZE=ON` turns them on). A change is done when the short check under "Working rules" passes.
