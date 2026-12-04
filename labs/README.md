# PerDia Labs

`labs/`, the program `perdia_labs`: no score, no lives, no waves, but the engine's menus, settings and screens round
it all the same. It draws vectors only.

PerDia Labs is no game: it is the engine's test bench. One program holds a small world, a "lab", for each engine
feature, so each feature can be seen, played and tested on its own, with nothing of a game round it. The first lab,
HELLO, turns a neon square and a 3D cube; every new engine feature adds its lab beside it.

**Controls:** Tab (or Page Down) opens the next lab, Page Up the one before, L a list to pick from (up / down or the
pointer, then Space or a click; L again, Backspace or pad B shut it). In a lab: Space or a click is FIRE, Left Shift or a right click is ALT, WASD moves,
the arrows look, and some labs follow the pointer and the wheel; each lab says what its keys do. Esc pauses. A gamepad
works too (RB / LB between labs, Y the list, A fire, X alt, the sticks). Leave it at the title and the demo goes
through the labs.

Every lab has a header strip along the top: its number and title (`LAB 1/39  HELLO`), a line about what it shows,
and the keys that move between labs.

## Run it

```sh
cmake -S . -B build-labs -G Ninja -DCMAKE_BUILD_TYPE=Debug -DPERDIA_GAMES=labs   # the labs alone (the default build has them too)
cmake --build build-labs
./build-labs/labs/perdia_labs
ctest --test-dir build-labs --output-on-failure                                 # labs.labs: every lab, automatically; labs.labs_interface: the interface labs' own checks
cd build-labs/labs && PERDIA_SCENE=bot PERDIA_LAB=hello PERDIA_SNAP=/tmp/shot PERDIA_SNAP_AT=2,6 ./perdia_labs
```

In a Debug build, `PERDIA_LAB=<name>` opens that lab and keeps the demo on it (the header says PINNED); `PERDIA_LAB=list`
opens the list; an unknown name logs the names there are. A saved frame takes the scene alone: for a lab that draws
in the interface's layer (LAYERS, UI in its clean style, UI SCREEN) add `PERDIA_SNAP_HUD=ui` to see that layer in it. Without `PERDIA_LAB` the demo (`PERDIA_SCENE=bot`, or the
title left alone) shows each lab for `demo_lab_seconds` (data/tuning.cfg) and moves on; the same file sets the
engine's `demo_seconds` long enough for one demo to show every lab. A frame of a snapshot run is raw BGRA,
1920 x 1080.

## The labs

| Lab | What it shows | Its file |
|---|---|---|
| HELLO | The labs themselves: a square of neon lines in 2D screen units (`render/neon.h`) that FIRE recolours with a flash and a sound (an event), and a cube drawn in 3D through a `View3` and `mesh3_draw_oriented` (`render3d/view3d.h`, `mesh3d_oriented.h`) that MOVE turns. The template for every lab | `game/lab_hello.c` |
| BAKE TEXT | A text file baked into the program at build time (`PERDIA_GAME_BAKE_TEXT` in `game.cmake`, `perdia_bake_text`): `data/bake_lab.txt` shown as the array `lab_bake_text`, quotes and backslashes as they are, with its bytes, lines and a checksum counted at the start. FIRE scrolls on, ALT back, the wheel a line | `game/lab_bake_text.c` |
| COCKPIT | A canopy frame and dash gauges over a flight (`ui/cockpit.h`): the speed tape, the throttle bar and the attitude ball follow the craft, and the frame sways against the world with the roll and the pitch. FIRE steps through three looks | `game/lab_cockpit.c` |
| DIALOGUE | The dialogue box (`ui/dialogue.h`) playing a scene written in the script format: lines that type out, pages, two speakers with their colours, a choice that sets a flag and a branch on it, looping for ever | `game/lab_dialogue.c` |
| DOORS 2D | Places joined by doors (`systems/places2d.h`): three rooms, a fade between them, a door that is disarmed until it is stepped out of, and a locked door with its key | `game/lab_doors2d.c` |
| DVEC3 | A scene a billion metres from the origin (`render3d/dvec3.h`): drawn from doubles round a floating origin it holds still; rounded to floats as it is, it snaps to a 64 m grid. FIRE switches the two | `game/lab_dvec3.c` |
| EYEVIEW | A plane seen from inside it (`render/eyeview.h`, the 2D-to-1D projection): shapes and an eye with its fan of rays from above, and below it the one line of light that eye sees, dimmed by fog | `game/lab_eyeview.c` |
| FAR BODIES | A vast planet, a moon and a near ship (`render3d/farscale3d.h`): the bodies drawn near from small numbers and sorted by their outline, or (FIRE) where they are and sorted by their centres, which hides the ship | `game/lab_far_bodies.c` |
| FOG 2D | Darkness with holes round lights (`render/fog2d.h`): a dark room under a following camera, a lantern, three lamps, and shapes dimmed by the light that reaches them. FIRE flickers, the wheel sets the lantern's reach, ALT zooms | `game/lab_fog2d.c` |
| JOBS | A job queue (`core/jobs.h`): each tick a field of 32 rows is split into one job a row, the lab waits for them and takes the rows in slot order, so the field and its hash are the same with 0, 2, 4 or 8 worker threads (FIRE cycles them), while the count of jobs each worker happened to run changes from tick to tick. The queue is made by the first update and shut down when the lab is left (`lab_on_leave`) | `game/lab_jobs.c` |
| JOURNAL | A journal of entries (`systems/journal.h`, `ui/journal_draw.h`): a panel with three tabs, a list newest first with unread dots, the oldest dropped when it is full. ALT writes it to text and reads it back, and shows the two match | `game/lab_journal.c` |
| KEPLER | Orbits from the clock (`render3d/kepler.h`): a star system in 3D with every body's place worked out from the time alone, its orbits drawn as rings, and a probe (FIRE) pulled step by step by the gravity wells it crosses | `game/lab_kepler.c` |
| LAUNCH LINES | The lines of numbers under a craft on the launch screen (`states/launch_lines.h`) for four sources: the labs' own hook, a sample hero, no hook (the engine's default) and a hook that answers none | `game/lab_launch_lines.c` |
| LAYERS | The layers of a frame (`render/layer.h`): a bright ring turns behind two panels of words, the left drawn in the scene (it blooms with the ring), the right in the interface's layer, over the finished picture (no bloom, round corners, sharp at the window's own pixels); a caption at the bottom is in the SHOW layer. FIRE moves the right panel between the layers. A snapshot of this lab takes the scene alone unless `PERDIA_SNAP_HUD` says otherwise | `game/lab_layers.c` |
| NOISE 3D | 3D gradient noise in doubles (`core/noise3d.h`): a flat slice through the field as a grid of cells, sliding through the third axis so the hills and hollows swell and merge. FIRE switches the field: plain (one octave), fBm (six octaves) and ridged (crests). Nothing is stored: the draw asks the noise for each cell | `game/lab_noise3d.c` |
| ORBIT 3D | Orbits stepped tick by tick (`render3d/orbit3d.h`) beside orbits from the clock (`render3d/kepler.h`), seen from above: a body on a circle stepped by velocity Verlet next to its ghost placed by the clock (the HUD gives how far apart), a craft that FIRE pushes prograde and ALT retrograde with the orbit it is on redrawn at once (`orbit_kepler_from_state`), and the planet's shadow as a cone with a soft edge, the body and the craft dimming inside it. The HUD gives each period and speed and the craft's light: SUNLIT, PENUMBRA or SHADOW | `game/lab_orbit3d.c` |
| ORTHO PICK | An orthographic view beside perspective (`render3d/view3d.h`, `view3_set_ortho`: ALT switches) and picking with the pointer (`render3d/pick3d.h`): a ring where its ray meets the ground, the pillar under it lit, FIRE selects | `game/lab_ortho_pick.c` |
| PARTICLES | Particles inside a zooming camera (`renderer_push_scale` / `renderer_pop_scale`: scales that nest): what is drawn after the particles keeps the zoom. ALT shows the old way, where it was lost | `game/lab_particles.c` |
| PEOPLE 2D | A small town that keeps its day (`systems/people2d.h`): six people walk to their schedules on a fast clock and say their barks, and the player's diamond is walked to a goal through the streets while FIRE is held | `game/lab_people2d.c` |
| POINTER STICK | Steering by where the pointer is, as a joystick's tilt (`input/pointer_stick.h`): the dead zone, the reach and the response curve drawn (FIRE steps the curve); ALT switches mouse-look on and off while running (`GAME_MOUSE_LOOK_ON`) | `game/lab_pointer_stick.c` |
| POLY2D | Turned shapes that collide by their shape (`physics/poly2d.h`): the separating axis test's least push-out drawn as an arrow, the corners that poked in, a ray that stops at the first edge, and the shape under the pointer | `game/lab_poly2d.c` |
| RIG 3D | Camera rigs (`render3d/rig3d.h`): first person, third person, orbit and top round one craft, FIRE steps through them with a blend; and the interface's seam to the view (`render/uiview.h`): a ring where each pillar's top is projected, the pillar nearest the pointer lit and named | `game/lab_rig3d.c` |
| ROUTES | Traffic on routes (`systems/route.h`): forty movers on four routes, the far ones placed by time alone and the ones near the player steered as bodies, within a budget and with a band between near and far | `game/lab_routes.c` |
| SAVE SLOTS | A game's progress kept in save slots (`systems/slots.h`), in memory here: three slot cards with status, label, play time and values; save, load, clear, and a damaged slot whose load is refused | `game/lab_save_slots.c` |
| SCREEN LAYOUT | The engine's screens other than the title as tables of parts (`ui/screen_layout.h`, `states/screen_tables.h`), each drawn small in a frame from its `ScreenLayout` and a content made up in the lab: FIRE steps through pause, settings, high scores, name entry and launch, ALT between the engine's default table and one changed as a game's `GAME_SCREEN_LAYOUT` hook would (parts moved and resized, one removed, a PANEL added, words in another face or in the interface's layer, a menu's rows in the real font, a backdrop drawn in code). What only one screen has (the score table, the letters, the craft) is a part of that screen's own kind: the lab draws made-up lines in the box the table gives it, with the corners marked, so a moved or resized part is seen to take its drawing with it. The menu works in both tables | `game/lab_screen_layout.c` |
| SCRIPT | A scene of dialogue played from text (`systems/script.h`): lines, a choice, flags, a branch, the lab's own verbs, a goal and a loop, with the script's source and an arrow at the step being played | `game/lab_script.c` |
| SDF FONT | The real font (`render/sdffont.h`): Inter Regular and SemiBold from a distance-field atlas at cap heights from 12 to 96 units, beside the vector font's display face at the same sizes; a line of kerned pairs and Latin-1 letters; one number that changes every tick drawn with tabular digits (its columns hold) and without (it jitters); and the atlas itself. FIRE holds the number still | `game/lab_sdffont.c` |
| SPEED FX | A wider view at speed and a jump (`render3d/speedfx3d.h`): the field of view opens and the dust streaks as the throttle rises; FIRE spools the drive up and a tunnel carries the ship away | `game/lab_speedfx.c` |
| SPHERES | Lit spheres and rings (`render3d/sphere3d.h`): four spheres of different looks under one orbiting light, a ringed giant whose rings split behind and in front of it, seen from every side and zoomed all the way in | `game/lab_sphere3d.c` |
| STORY FRONT END | The title menu a story game would declare (`ui/front_menu.h`): CONTINUE, NEW GAME, LOAD and the engine's rows, each choice routed as the title routes it and answered with what the title would do, beside the arcade front end | `game/lab_story_frontend.c` |
| SYNTH | A synthesiser layer that starts late (`delay`) or strikes each stepped note again (`restrike`: `audio/sfx_internal.h`): a ding-dong, a bell rung three times and an echo (`game/sfx.def`), each beside the same sound without the fields, their waveforms drawn from `sfx_render` with a mark at every strike. The arrows (or a click) pick, FIRE plays, ALT plays the before | `game/lab_synth.c` |
| TILE MAP MINIMAP | A tile map's minimap in a HUD corner (`ui/tilemap_minimap.h`): a generated map walked top-down, its walls bright once seen, the camera's view, the far room's marker held at the rim. FIRE switches centred and whole | `game/lab_tilemap_minimap.c` |
| TITLE LAYOUT | A title screen as a table of parts (`ui/screen_layout.h`, `ui/title_layout.h`), drawn small in a frame from a `ScreenLayout` and a content made up in the lab: FIRE steps through the default layout and the three others (`title_layout_left`, `_low`, `_poster`), ALT through three ways of drawing the words (the display face in the scene, the round face with a gradient and a shadow, the real font in the interface's layer); the menu works in every layout, the layouts that leave room have a part the lab draws itself, as a game's `GAME_SCREEN_DRAW` hook would, and two layouts lie over a backdrop drawn in code that their BACKDROP part carries (stars, the grid) | `game/lab_title_layout.c` |
| TRACKPAD | What scrolling and pinching read (`input/input.h`): two fingers pan a map both ways at once (`Input.wheel`, `wheel_x`), a pinch zooms it (`Input.pinch`), with the three readings as bars and traces beside it | `game/lab_trackpad.c` |
| UI | The interface's pieces (`ui/ui.h`), every one: on the left the reading pieces (words, a note, values, a bar, key prompts), on the right the acting ones (a button, a switch, a slider, a stepper, a choice of a few on one row, a list), which change the lab's numbers. The pointer (move, click, drag, the wheel) or the keys and a pad (walk the focus, change the piece in focus, confirm). One function of pieces called in a tick's pass and a frame's pass, reading the state as `const` and changing one small struct. ALT swaps the neon and the clean style; MOVE LEFT makes the interface a readout and live again (`ui_set_enabled`); the prompts name the keys the actions are bound to now (`ui/ui_keys.h`); a line counts the pieces and their vertices | `game/lab_ui.c` |
| UI SCREEN | Pins, a screen, backdrops and styles from text, all on the pieces: bodies circling in 3D each carry a label pinned through a `UiView` (`render/uiview.h`), an arrow at the edge when out of the picture, and can be picked (`ui_pin_button`); ALT opens an overlay of three pages (`ui/ui_screen.h`: OPTIONS, LOOK, HELP) over the live world or a backdrop made in code (`ui/ui_backdrop.h`: a veil, a gradient, stars, a grid, a nebula); its four looks are text files baked into the program (`ui_style_parse`: the engine's `neon.style`, `clean.style` and `round.style`, the labs' `data/dusk.style`); a pin's label keeps clear of the other pins' and of the readout's panel. Usable with a gamepad alone | `game/lab_ui_screen.c` |
| VECFONT | Every printable ASCII character in the vector font's three faces (`render/vecfont.h`, `render/font.h`), a paragraph measured and wrapped into a box in each, whose width and letter size can be changed, and a page of styled text (`FontStyle`: bold, light, italic, a gradient, a shadow, spacing, flat and glowing) | `game/lab_vecfont.c` |
| WANTS BACK | "Back" closing a screen the World draws inside play (`states/play_back.h`, the `GAME_WANTS_BACK` hook): Backspace or pad B shut the lab's panel instead of pausing; ALT switches whether Esc goes to the lab too | `game/lab_wants_back.c` |

The list itself, with each lab's one line, is `game/labs.def`; each lab's header (`game/lab_<name>.h`) says in full
what it shows and what its keys do.

## Adding a lab

Every new engine feature comes with a lab (decided 2026-12-01, PLAN.md). The full recipe is in
[docs/guide/09-engine-work.md](../docs/guide/09-engine-work.md#an-engine-features-lab); in short:

1. `game/lab_<name>.h` and `game/lab_<name>.c`, copied from `lab_hello.h` / `.c`, `hello` and `Hello` renamed. The
   state is fixed-size data with no pointer it owns; start and update are pure (they read the `LabTick` of
   `game/lab_tick.h` and nothing else), draw only reads, and the bot sets a player's controls.
2. One line in `game/labs.def`: `LAB(ID, name, Type, "TITLE", "ONE LINE ABOUT IT")`, in the vector font's
   characters. HELLO stays first; the others go in alphabetical order, so branches merge easily.
3. One line in `game/lab_headers.h`: `#include "game/lab_<name>.h"`.
4. One line in `game.cmake`'s sources: `game/lab_<name>.c`.
5. Optional: a `test_lab_<name>` of its own in `labs/tests/test_labs.c` (an interface lab's: `test_labs_interface.c`). Without it the lab is still started,
   played by its bot for ten seconds, replayed from the same seed and compared byte for byte, and drawn into a
   collecting renderer that must not overflow (and the draw must leave the state's bytes as they were).

A lab that makes GPU objects of its own registers a release for them with `lab_gpu_on_release` (`game/lab_gpu.h`; SDF FONT
is the example). A lab that
owns something else outside its state (threads, a job queue) hands its release to `lab_on_leave` (`game/lab.h`; JOBS).
A lab with an interface keeps a `Ui` in its state and calls one function of pieces from its update and its draw, the
draw on a copy of the `Ui` and of what the pieces may change (UI is the example).

A lab's own numbers are named constants at the top of its `.c` file; the labs' shared numbers (the header strip,
the list, the demo) are in `data/tuning.cfg`. A lab may emit the labs' events (`EVT_LAB_PING`, `EVT_LAB_BOOM`:
`game/events.def`) or any of the engine's for its sounds, or `EVT_LAB_SOUND` with any sound's `SfxId` as its value
(the labs' `GAME_SOUND_FOR_EVENT` hook plays it: `game/lab.c`); the labs' own sounds are in `game/sfx.def`.

## How it is built

| File | Its job |
|---|---|
| `game/labs.def` | The list of labs, one `LAB(...)` line each |
| `game/lab_headers.h` | Every lab's header, one `#include` each |
| `game/lab_tick.h` | `LabTick`: what a lab's update is handed (the input, the step, its clock, the events, a generator); `lab_emit` |
| `game/lab.h`, `game/lab.c` | Made from the list: `LabId`, the `LabState` union, the table of names and lines, and `lab_start` / `_update` / `_draw` / `_bot` |
| `game/lab_hello.h`, `game/lab_hello.c` | The HELLO lab, the template |
| `game/lab_gpu.h`, `game/lab_gpu.c` | The labs' GPU releases, and the GPU shutdown hook |
| `game/world.h`, `game/world.c` | The World: the open lab and its state, the list, moving between labs; the engine's contract (always playing, nothing scored) |
| `game/scene_draw.c` | A frame: the lab, the header strip, the list |
| `game/demo_bot.c` | The demo: the lab's bot, and the next lab every `demo_lab_seconds` (one demo, `demo_seconds` long, goes through them all) |
| `game/dev.c` | Debug: `PERDIA_LAB` |
| `game/actions.def` | The controls every lab shares |
| `game/backdrop.c`, `game/ship.c`, `game/howto_pages.c` | The menus' backdrop, the one "craft", HOW TO PLAY |
| `tests/test_labs.c` (`labs/tests/test_labs.c` from the repository's root) | Every lab (played, replayed, drawn), the list, moving between labs, the demo |
| `tests/test_labs_interface.c`, `tests/labs_test.h` | The interface labs' own checks (UI, UI SCREEN, TITLE LAYOUT, SCREEN LAYOUT); what the two test files share |
