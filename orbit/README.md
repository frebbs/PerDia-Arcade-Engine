# PerDia Orbit

`orbit/`: the engine's 3D example, and the whole engine in one game. It draws in 3D through the 2D batch (far to near,
no depth buffer), the look of the engine's projected 3D games.

<p align="center">
  <img src="../docs/media/orbit-dive.webp" alt="PerDia Orbit: the fighter dives through the dock in the station's hub, carrying three power cells" width="800"><br>
  <sub>A dive through the dock with three cells. The walls reach past the camera and are cut at its near plane, so nothing vanishes as you pass.</sub>
</p>

A fighter flies every way up (it yaws, pitches and rolls) round THE SPINDLE, a ring station in orbit round a gas giant.
Raiders hunt you, bombers dive at the ring and seed a swarm that spreads over its hull, mines arm when you come near,
and the smallest rocks leave power cells: carry them through the dock in the station's hub to scrub the swarm away.
Four weapons, a target lock, a radar, three fighters, three modes and seventeen achievements. The engine's 3D example.

**Controls:** the mouse turns, W / S thrust and brake, Q / E roll, the left button fires, the wheel picks a weapon,
Esc pauses. A gamepad works too. Leave it at the title and its bot plays.

Run it from a build with `./build/orbit/perdia_orbit`. In a Debug build `PERDIA_ORBIT_VIEW=dock|ring|roll|dive|fight` opens
straight onto a scene; its pictures and clips are listed in [docs/media/shots-orbit.cfg](../docs/media/shots-orbit.cfg).

## What it uses

Every row is an engine part a game gets by including a header; the right-hand column is where PerDia Orbit uses it.

| In the game | Engine part | In `orbit/game/` |
|---|---|---|
| A camera that banks with the fighter | `View3R`, a camera that rolls (`render3d/orient3d.h`), and a chase camera that follows a full orientation (`render3d/chase3d.h`) | `flight.c`, `scene_draw.c` |
| The fighter's turns, tumbling rocks | Quaternions and bases: `quat_mul`, `quat_nlerp`, `quat_to_basis` | `flight.c`, `rocks.c` |
| Fighters, raiders, bombers, mines, rocks, crates, cells | 3D vector meshes turned any way round, lit by the sun, with back-face culling (`mesh3d_oriented.h`) | `shapes.c`, `scene_draw.c` |
| The station, the ships, the effects in the right order | Far-to-near drawing with no depth buffer (`painter3d.h`) | `scene_draw.c` |
| Flying into the dock without holes | Near-plane clipping through a rolling camera (`clip3d.h`, new in 0.16) | `scene_draw.c` |
| Explosions, exhaust, sparks off the hull | 3D particles, drawn through the rolling camera (`particle3d.h`) | `flight.c`, `foes.c`, `arms.c` |
| Sliding along the ring, bouncing off rocks | Push-out for balls against boxes, capsules and balls (`physics/collide3d.h`) | `station.c`, `rocks.c` |
| Shots that never pass through a thin thing | Swept balls and rays (`collide3d.h`) | `arms.c`, `station.c` |
| Raiders leading their shots; the lock and its ring | `aim3_solution`, `aim3_lock_update`, `aim3_fire_direction` (`physics/aim3d.h`) | `foes.c`, `arms.c` |
| Raiders and seekers that turn towards a target | `vec3_turn_towards`, `vec3_steer_keep_speed` (`render3d/math3d.h`) | `foes.c`, `arms.c` |
| The radar, the lock brackets and the lead ring | `ui/radar.h`, `ui/reticle.h` | `hud_draw.c` |
| Far things fading into the dark | `fog3_linear` (`render3d/fog3d.h`) | `scene_draw.c` |
| The swarm on the hull | A spreading grid that wraps (`physics/spread.h`) | `station.c` |
| Four weapons with rounds and levels | A weapon rack (`systems/rack.h`) | `arms.c`, `loot.c` |
| Power cells in the cargo bay | An inventory and its row of slots (`ui/inventory.h`) | `loot.c`, `hud_draw.c` |
| The station's radio | Speech lines (`ui/speech.h`) | `world.c`, `loot.c`, `hud_draw.c` |
| Shield, rack and radar where the tuning file says | HUD anchors (`ui/hud.h`) | `hud_draw.c` |
| Stars and dust, stored nowhere | Hashed stars round a rolling camera and dust round the eye (`render3d/sky3d.h`) | `sky.c` |
| Points, the combo, extra lives, the screen's shake | The run's rules (`systems/run.h`) and screen shake (`render/shake.h`) | `world.c`, `foes.c`, `scene_draw.c` |
| Mouse-look, the wheel, analog triggers | `GAME_MOUSE_LOOK`, wheel bindings, `input_amount` (`input/input.h`) | `flight.c`, `actions.def` |
| Its own controls, in its own words | `game/actions.def`: actions, axes, default keys, pad and mouse | `actions.def` |
| Mouse speed, invert pitch, chase or cockpit, aim help | `game/settings.def` and `GAME_APPLY_SETTINGS` | `settings.def`, `world.c` |
| Title, launch, pause, settings, controls, how to play, scores, achievements, stats | The engine's screens, filled from the game's lists | `howto_pages.c`, `*.def`, `data/` |
| A fighter opened by an achievement; the launch screen's numbers | `GAME_SHIP_ACHIEVEMENT`, `GAME_LAUNCH_LINES` | `ship.c` |
| Debug views for footage and checks | `GAME_DEV_SCENE` and snapshot runs | `dev.c` |
| Every number in one file | The tuning file, baked in, reloaded with F7 | `data/tuning.cfg` |

## How it is built

About 4,400 lines of C in sixteen files and their headers, about 180 tuned numbers in one data file, seventeen achievements in another, and two
test programs that fly whole games without a window. Every file starts by saying its job.

| File | Its job |
|---|---|
| `world.h`, `world.c` | The state of a game (plain data in fixed arrays: no `malloc`) and the order of a tick; waves, score, the combo, the shield, the game's end |
| `flight.c` | The controls and motion of the fighter; the camera, moved in the tick so tests can see it |
| `station.c` | The ring, hub, dock and spokes as shapes; pushing things out of them; the swarm's grid on the torus |
| `foes.c`, `rocks.c` | Raiders, bombers and mines; rocks that tumble and break |
| `arms.c`, `loot.c` | The rack, the lock, shots and bolts; cells, crates and the dock |
| `shapes.c` | The meshes and their palettes, as data |
| `scene_draw.c`, `hud_draw.c`, `sky.c` | Drawing: the 3D scene in one sorted list, the HUD, the planet and stars |
| `demo_bot.c`, `dev.c`, `backdrop.c`, `ship.c` | The demo pilot, the debug views, the menus' 3D backdrop, the three fighters |

**One tick** (`world_update`, 60 a second) runs the same steps in the same order, so a seed and the inputs always
replay the same game: the fighter flies, its weapons and the lock work, shots and bolts fly and hit, foes fly and fire,
rocks tumble, cells and crates are picked up and the dock is checked, the ring turns and the swarm spreads, the camera
follows. The rules never draw or play a sound: they **emit events**, and the engine turns those into sounds,
achievements and stats.

Turning about the fighter's own axes is three small quaternions, multiplied on the right (`flight.c`):
```c
Quat q = f->q;
q = quat_mul(q, quat_from_axis_angle(vec3(0.0f, 1.0f, 0.0f), t.x));   /* yaw about its up     */
q = quat_mul(q, quat_from_axis_angle(vec3(1.0f, 0.0f, 0.0f), t.y));   /* pitch about its right */
q = quat_mul(q, quat_from_axis_angle(vec3(0.0f, 0.0f, 1.0f), -t.z));  /* roll about its nose   */
f->q = quat_normalise(q);
```
A raider's shot, led to where the fighter will be (`foes.c`):
```c
const Aim3Shot shot = { tune.bolt_speed, 0.0f, tune.bolt_life };   /* no gravity in space */
if (!aim3_solution(from, f->vel, p->pos, p->vel, shot, &dir)) return;
```
And the whole 3D scene, drawn far to near through the rolling camera (`scene_draw.c`):
```c
painter3_clear(&painter);
queue_panels(&view, spin);           /* the ring's hull panels that face the camera */
queue_hub(&view);                    /* the hub and the dock's walls                */
queue_moving(w, &view, alpha);       /* foes, rocks, shots, pickups, the fighter, particles */
painter3_sort(&painter);
for (int k = 0; k < painter.count; k++) draw_item(w, r, &view, &painter.items[k], alpha);
```

**How it is checked.** `ctest` runs the engine's tests built with the game and its own: the fighter's turns about its
own axes, a half-pulled trigger giving half the thrust, the station's shapes and the hull's cells, the swarm spreading
across the torus's seams and being shot off, a bomber seeding the ring, the lock, the rack and crates, docking, the
shield and rocks, every closed mesh facing outwards, whole frames drawn into a renderer that only collects vertices
(none dropped, every one a real number, from inside the dock with the camera rolled too), and the demo bot flying two
minutes with the achievements and stats listening. In a Debug build the debug views
(`PERDIA_ORBIT_VIEW=dock|ring|roll|dive|fight`) open straight onto a scene, and snapshot runs save its frames.
