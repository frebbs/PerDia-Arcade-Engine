# Plan

## Why
PerDia Arcade Engine is the engine for neon arcade games in C17 + SDL3 / SDL_GPU: flat 2D (fixed shooters, side views,
top-down rooms) and perspective 3D drawn through the same 2D batch (a fighter flying every way up round a ring
station). It began as the engine two arcade games shared ([Neon Thicket](https://github.com/frebbs/Neon-Thicket) and
[Neon Bulwark](https://github.com/frebbs/Neon-Bulwark), both now archived) and was called Neon Kit up to 0.54 (its old
repository, [Neon-Kit](https://github.com/frebbs/Neon-Kit), is archived and points here), then PerDia Engine
(0.55 to 0.62), when it also grew a lit, depth-buffered 3D pass for worlds seen from inside.

## The split (decided 2026-12-04, done in 1.0)
The 2D and the projected 3D are one engine, **PerDia Arcade Engine**; the lit 3D is the separate **PerDia Engine**.
The cut was made at tag `split-base` (PerDia Engine 0.62): this repository kept core, the 2d part and the 3d part,
the games `sample`, `arena`, `rooms` and `orbit`, the labs and the starter, and lost the `fps` part and everything only
it used (CHANGELOG.md, 1.0). The version restarted at 1.0 for the new project. The two engines share their core by
copy: a fix found in one may be offered to the other by hand; they are otherwise different projects, and this one takes
nothing lit.

## Direction
Stable. The 2D and projected parts are mostly complete for what they are for, and change rarely. From 1.0 the engine
takes fixes and small additions, each with a lab, a test and a CHANGELOG entry; the contract may still change (no
compatibility shim is kept) when a game's needs show something wrong, and CHANGELOG.md's migration lines say what an
older game does.

What is kept from the start: plain C17, a deterministic world (a pure function of its seed and its inputs), fixed memory
with noted ownership, everything testable without a window, vectors only (art files belong to a game), code-first (no
editor of its own, no scripting language), the labs, and the size and part limits.

**The test bed is the engine's own** (decided 2026-12-02): new functionality is tried in a lab (`labs/`) and in the
examples. A new project starts from the starter (`tools/new_game.py`).

## The name
The project is **PerDia Arcade Engine**, version 1.0 from 2026-12-04. Kept on purpose from the earlier names: the `PERDIA_`
and `perdia_` prefixes in code and the build (`PERDIA_ENGINE_*`, the library `perdia`, `PERDIA_ENGINE_DIR`), the programs'
names (`perdia_orbit` and the rest), a game's own save folder (`perdia/perdia-<name>`), and the words of the LOOK
(`render/neon.h`, `neon_line`, `ui_style_neon`, `neon.style`), which name a drawing style and not the project. The
folder a game finds the engine in is `../perdia-arcade-engine`.

## The interface (designed 2026-12-02)
What a person reads and acts through, in a game, a viewer or a world: the HUD, the screens round it (options,
settings, help) and their backdrops. One set of pieces, taken as a project needs them, over any of the renderers.

**Decisions**
- **The world's renderers stay separate, with no single call over them.** The 2D batch and the projected view
  (`render3d/view3d.h`, `render/eyeview.h`) take different things (shapes, a map and an eye, a scene of meshes); one call
  over both would be the least of each. What is standard is the FRAME: the
  world's layers, then the post-effects, then the interface. And one seam between them, a `UiView`: "where on screen
  is this world point" and "what ray is under this screen point", filled by whichever renderer drew the world. Labels
  pinned to things and picking go through it, so the interface never asks which renderer is in use.
- **The interface has its own pass, after the post-effects, at the window's own pixels.** It is not bloomed or graded
  and stays sharp when the world is drawn smaller than the window (the scene capped at 1080p under a 4K window).
  The bloomed look is kept as a choice of the style: a piece drawn "in the scene" goes through the 2D batch as today,
  which is what an arcade game wants.
- **Pieces are calls, not objects.** `ui_panel`, `ui_label`, `ui_value`, `ui_bar`, `ui_button`, `ui_slider`,
  `ui_list`, `ui_prompt`: each draws itself and returns what the person did to it this tick. No tree of widgets is
  kept; the only state is one fixed `Ui` (the pointer, the piece in focus, the layout's stack), owned by the host.
  Decided: the older pieces (radar, minimap, reticle, cockpit, inventory, speech, toast) are placed by the same
  layout. Built so far: they are drawn as before, each with its own layout numbers, and are not yet placed by the
  new layout (TECH_DEBT TD-042).
- **One input for every piece:** a small `UiInput` (the pointer, confirm, back, the four directions, adjust), made
  from a host's raw `HostInput` or from a game's `Input` actions by two small adapters. Pointer and keys come first;
  the directions are in the struct from the start so that a pad's navigation is added without changing a piece.
- **Layout: the nine anchors, and rows and columns inside a panel.** Units are 1/1080 of the picture's height, so
  1080p is the plain case and 4K is the same layout with twice the pixels. The picture stays 16:9 (letterboxed
  otherwise, as now); other shapes are not designed for.
- **Style is apart from layout:** a `UiStyle` (the font and its sizes, colours by role, a panel's shape and
  opacity, in the scene or after it). The engine carries `neon` (the arcade look, the vector font, bloomed) and
  `clean` (for worlds: a real font, dark panels, no bloom); a project makes its own from either.
- **Two kinds of font.** The vector font (`render/vecfont.h`) stays the arcade face. Beside it, a real font under an
  open licence (SIL OFL), baked at build time into a distance-field atlas so one atlas is sharp at 1080p and 4K. The
  font file and its licence are the one exception to "no art files in this repository".
- **Layers, and what a recording takes.** Every piece is drawn into a layer: WORKING (what the person uses) or SHOW
  (made for a clip). A host or a game says once what a snapshot or a recording takes: the world alone (the default),
  the world with SHOW, or everything. A show HUD is a separate, optional thing a project adds; nothing makes one from
  the working HUD.
- **Screens are panels over the world, or over a backdrop.** Options, settings and help are built from the same
  pieces. A backdrop is drawn in code, still or moving (a colour, a vector picture, stars, a parallax, a world on a
  slow tour). The arcade screens in `states/` are tables of parts (below), and `ui/hud.h` stays while a 2D game
  uses it: every example game keeps building.
- **The title screen is a table of parts** (decided 2026-12-02): the backdrop, the logo, the line under it, the
  menu, the hi-score line, the hint, and parts of a game's own, each with a place, an alignment and a way its words
  are drawn. The default is the arcade title exactly as it was; a game moves, restyles, removes and adds parts through
  a hook (`GAME_SCREEN_LAYOUT`, one for every screen), as it already chooses the menu's rows, and the engine carries a few other layouts to
  start from. The other arcade screens (pause, settings, controls, how to play, high scores, achievements, name
  entry, launch) are tables of the same parts, each with its default unchanged; one hook serves every screen.
- **Speed is part of done.** Below 60 frames a second is a failure, judged on the Linux machine
  ([docs/HARDWARE.md](docs/HARDWARE.md)) at 1080p and at 4K. The Intel Mac the work is done on for now is not held
  to 60 frames a second at 4K (decided 2026-12-02). The interface's pass has a budget of 0.5 ms a frame at 4K, a few
  draw calls (one per atlas), no allocation in a frame. Decided: its lab shows its time and a test counts its
  vertices. Built: the UI lab shows its pieces and their vertices, and tests bound them; the pass's time is not
  measured yet (TECH_DEBT TD-035).
- **Views of a world** (first person, third person, an orbiting or a map view) are camera rigs, not interface: a
  small part of their own, switched from the HUD.

**The order of building** (each with a lab and a test on the collecting pass)
| # | Piece | Shows as |
|---|---|---|
| 1 | The interface pass, the layers and the recorder's choice | the interface drawn sharp after the post-effects; a recording without it |
| 2 | The real font: the bake, the atlas, the text call | the same lines in the `clean` style at 1080p and 4K |
| 3 | `Ui`, `UiInput` and its two adapters, the layout, the style, the reading pieces (panel, label, value, bar) | a host's readout on the same code |
| 4 | The acting pieces (button, slider, list, prompt) with pointer and keys | the UI lab: a switch flipped and a number changed from the interface |
| 5 | `UiView`, labels pinned to the world, picking | a lab: a body picked, its readout shown |
| 6 | Camera rigs | a lab: first and third person, switched from the interface |
| 7 | Backdrops and an options and help overlay | a screen over a moving backdrop made in code |
| 8 | Pad navigation | every piece reached without a pointer |
| 9 | The title screen as parts | the default unchanged; a 3D example with its own layout |
| 10 | The other arcade screens as parts | every default unchanged; one screen restyled in an example |

**The font is Inter** (decided 2026-12-02; SIL Open Font License), regular and semibold, with digits of one width
for numbers that change. **Open:** the interface's pass measured at 4K on the Linux machine.

## How the work is checked (decided 2026-12-02)
A change is done when the build has zero warnings and `ctest` passes: once, when the code is finished. A branch that
passes is merged to `main` at once. Sanitizer builds, clang-tidy, soak runs, replay fingerprints and
`tools/check_games.sh` are for a release, or when asked for. Before this date every
change ran all of them, and every document was brought up to date with every change; both cost more than the code.

## Hardware
Work is done on the Linux workstation of [docs/HARDWARE.md](docs/HARDWARE.md) (an AMD Ryzen and Radeon
desktop on Linux); macOS is kept building ([docs/BUILDING_ON_MACOS.md](docs/BUILDING_ON_MACOS.md)) but is not the main path.
