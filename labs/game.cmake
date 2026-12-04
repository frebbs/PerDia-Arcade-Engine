# =============================================================================
# game.cmake: what the labs add to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (PERDIA_GAMES). PerDia Labs is one program of many small labs, one per
# engine feature (game/labs.def); each lab is a .c file in the list below.
# See labs/README.md and docs/guide/09-engine-work.md ("An engine
# feature's lab").
# =============================================================================

# The id (the build folder <build>/labs/, the tests' prefix labs.) and the program.
set(PERDIA_GAME_ID labs)
set(PERDIA_GAME_EXE perdia_labs)

# The program's code, relative to this folder. A new lab adds ONE line in
# the labs' part, HELLO first and then in alphabetical order (as game/labs.def).
set(PERDIA_GAME_SOURCES
        game/world.c
        game/scene_draw.c
        game/demo_bot.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
        game/dev.c
        game/lab.c
        game/lab_gpu.c
        # The labs, one line each:
        game/lab_hello.c
        game/lab_bake_text.c
        game/lab_cockpit.c
        game/lab_dialogue.c
        game/lab_doors2d.c
        game/lab_dvec3.c
        game/lab_eyeview.c
        game/lab_far_bodies.c
        game/lab_fog2d.c
        game/lab_jobs.c
        game/lab_journal.c
        game/lab_kepler.c
        game/lab_launch_lines.c
        game/lab_layers.c
        game/lab_noise3d.c
        game/lab_orbit3d.c
        game/lab_ortho_pick.c
        game/lab_particles.c
        game/lab_people2d.c
        game/lab_pointer_stick.c
        game/lab_poly2d.c
        game/lab_rig3d.c
        game/lab_routes.c
        game/lab_save_slots.c
        game/lab_screen_layout.c
        game/lab_script.c
        game/lab_sdffont.c
        game/lab_speedfx.c
        game/lab_sphere3d.c
        game/lab_story_frontend.c
        game/lab_synth.c
        game/lab_theme_face.c
        game/lab_tilemap_minimap.c
        game/lab_title_layout.c
        game/lab_trackpad.c
        game/lab_ui.c
        game/lab_ui_screen.c
        game/lab_vecfont.c
        game/lab_wants_back.c
)

# Text files baked into the program (perdia_bake_text): "<file> <C name>" pairs.
# The BAKE TEXT lab shows its file as the array lab_bake_text ("baked/lab_bake_text.h").
# The UI SCREEN lab bakes four interface styles (ui/ui.h: ui_style_parse): the
# three the engine ships as text, and one of the labs' own.
set(PERDIA_GAME_BAKE_TEXT
        data/bake_lab.txt lab_bake_text
        ../assets/styles/neon.style lab_style_neon
        ../assets/styles/clean.style lab_style_clean
        data/dusk.style lab_style_dusk
        ../assets/styles/round.style lab_style_round
)

# The engine version these labs were last built with (CMakeLists.txt's VERSION).
set(PERDIA_GAME_NEEDS_ENGINE 0.54)

# The tests: tests/test_labs.c, every lab of game/labs.def, automatically;
# tests/test_labs_interface.c, the interface labs' own checks.
set(PERDIA_GAME_TESTS labs labs_interface)

# The tidy target analyses the tests too (tests/*.c), not only game/.
set(PERDIA_GAME_TIDY_TESTS ON)
