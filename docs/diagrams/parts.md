# The parts

The same code seen by what a game needs: a **core** every game uses, a **2d** part and a **3d** part. Every game is built
with all of them (the linker leaves out what a game never calls); the parts say which half of `src/` a reader of one
kind of game needs.

```mermaid
flowchart BT
    core["core: core/, input/, audio/, states/, systems/ (save, scores, achievements, stats, rack, run, kvfile, lineparse), ui/ menu, toast, theme, hud, inventory, speech, ui (the interface's pieces), ui_screen, ui_backdrop, render/ renderer, layer, postfx, shader, texture, font, vecfont, sdffont, uiview, neon, art, particles, shake, backdrop_lights, physics/wrap.h, render3d/math3d.h, render3d/dvec3.h"]
    p2d["2d: physics/ ground, landgen, blocks, tilemap, mapgen, flow, spread, cellwall, shots2d, aim2d, render/ camera, shape, parallax, starfield, atlas_clip, uiview2d"]
    p3d["3d: render3d/ views, painter, meshes, billboard, clip, orient, particles, fog, sky, chase, shake3d, landdraw, kepler, orbit3d, rig3d, uiview3d, physics/ collide3d, aim3d, heightmap, scatter, ui/ radar, minimap, reticle, blip"]
    p2d --> core
    p3d --> core
    sample(["sample, arena, rooms"]) --> p2d
    orbit(["orbit"]) --> p3d
```

An arrow points from a part to a part it needs (`tools/check_parts.py` checks the includes against the `PERDIA_ENGINE_PART_*`
lists in CMakeLists.txt, with no exceptions). `physics/wrap.h`, `core/hash.h` and `core/noise.h` are shared by 2d and 3d
and count as core, and so does `render3d/math3d.h` (the `Vec3` maths `wrap.h` uses: header only). A 2D game includes
no `render3d/` header; a projected game may use everything.
