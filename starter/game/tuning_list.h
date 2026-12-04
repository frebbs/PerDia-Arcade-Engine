/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every one of this
 * game's tuned numbers
 *
 * Part of the GAME MANIFEST. The VALUES live in data/tuning.cfg: the one
 * place to change them. At build time tools/bake_tuning.py checks the file
 * against this list and bakes it into the program; a Debug build re-reads
 * it while playing (F7). The code reads a number as tune.name (core/tuning.h).
 * The engine's own numbers (menus, the HUD's text size and margin, the
 * difficulty levels, player_shots) are in core/tuning_engine_list.h with
 * defaults in core/tuning_engine.cfg; data/tuning.cfg changes one by giving it
 * a value, without a line here.
 *
 *     TF(name, min, max, "what it means")   a float
 *     TI(name, min, max, "what it means")   an int
 *     (TFA / TIA: a row of numbers, one per difficulty or craft: the engine's sample/)
 *
 * min and max are guard rails against typos (the build stops with a
 * message), not design limits. Distances are in game units (the screen is
 * 1920 x 1080), times in seconds, speeds in units per second.
 *
 * A new number is a line here AND a "name = value" line in
 * data/tuning.cfg (the build says if one is missing).
 *
 * An "X-macro" list: no #pragma once on purpose. It is #included several
 * times, each time with TF and TI defined differently: tuning.h turns every
 * line into a struct field, tuning.c into a row of the name/range table.
 * ============================================================================= */

#ifndef TSECTION
#define TSECTION(title)
#endif

TSECTION("The field and the player")
TF(field_margin, 0.0f, 400.0f,
   "the field's edge, units in from the screen's")
TF(player_speed, 0.0f, 4000.0f,
   "how fast the player moves, units per second")
TF(player_size, 4.0f, 400.0f,
   "the player's size across, units")

TSECTION("Looks")
TF(vector_line_width, 0.5f, 12.0f,
   "the width of the shapes' lines, units")
TF(backdrop_field_strength, 0.0f, 1.0f,
   "how bright the drifting lights are behind play (the menus: 1)")
