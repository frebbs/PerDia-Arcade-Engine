# =============================================================================
# arena/game.cmake: what the ARENA game adds to the build
#
# The engine's CMakeLists.txt includes this file from every game folder it
# builds (PERDIA_GAMES). A game says here what it is called and which source
# files it has; the engine does the rest.
# =============================================================================

# A short id (letters, digits, _): the game's folder in the build tree
# (<build>/arena/) and the prefix of its test names (arena.systems...).
set(PERDIA_GAME_ID arena)

# The executable's name.
set(PERDIA_GAME_EXE perdia_arena)

# The game's own code, relative to this folder. New .c files go in this list.
set(PERDIA_GAME_SOURCES
        game/world.c
        game/world_enemies.c
        game/world_objects.c
        game/world_draw.c
        game/scenery.c
        game/demo_bot.c
        game/backdrop.c
        game/ship.c
        game/howto_pages.c
)

# The engine version this game was last built with (CMakeLists.txt's project
# VERSION). A note, not a gate: the build never stops over it. If it names a
# NEWER engine than the one building the game, CMake prints a warning (a
# missing header or function may follow) and goes on; an older number says
# nothing. CHANGELOG.md says what each version changed for a game.
set(PERDIA_GAME_NEEDS_ENGINE 0.6)

# The game's own tests (tests/test_<name>.c in this folder).
set(PERDIA_GAME_TESTS arena)

# The tidy target analyses this game's tests too (tests/*.c), not only game/.
set(PERDIA_GAME_TIDY_TESTS ON)
