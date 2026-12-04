/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every gameplay number
 *
 * Part of the GAME MANIFEST (the lists a game supplies to the engine): the
 * game's OWN numbers. (The engine's numbers, the layout of its menus and
 * screens, are in core/tuning_engine_list.h with defaults; a game changes one
 * by giving it a value in data/tuning.cfg, without listing it here.)
 * The VALUES live in data/tuning.cfg: that file
 * is the one place to change them, for every build. At build time
 * tools/bake_tuning.py reads it and writes <build>/generated/tuning_values.h,
 * which is compiled into the game, so a Release build plays exactly what
 * the file says (and players can't change it afterwards). Debug builds can
 * also re-read the file while playing: F7.
 * The engine reads it as core/tuning.h.
 *
 * Each line here is one number:
 *     TF(name, min, max, "what it means")   a float (a decimal number)
 *     TI(name, min, max, "what it means")   an int  (a whole number)
 *     TFA(name, count, min, max, "what it means", "names of the columns")
 *     TIA(...)                               the same, ONE VALUE PER TYPE:
 *         a row of 'count' numbers, e.g. one per difficulty. In the file:
 *         difficulty_lives = 5 3 3 2   (the columns are named in the comment)
 *         The code reads tune.difficulty_lives[DIFFICULTY_HARD].
 * The code reads it as tune.name. Distances are in game units (the screen
 * is 1920 x 1080), times in seconds, speeds in units per second.
 * min and max are guard rails against typos in the file (the build stops
 * with a message), not design limits.
 *
 * Adding a number: a line here AND a "name = value" line in data/tuning.cfg
 * (the build tells you if one is missing).
 *
 * HOW IT WORKS (an "X-macro"): this file has no #pragma once on purpose. It
 * is #included several times, each time with TF and TI defined differently:
 * tuning.h turns every line into a struct field, tuning.c into a row of the
 * name/range table. One list, several uses.
 * ============================================================================= */

#ifndef TSECTION
#define TSECTION(title)
#endif
#ifndef TFA
#define TFA(name, count, lo, hi, doc, cols)
#endif
#ifndef TIA
#define TIA(name, count, lo, hi, doc, cols)
#endif

TSECTION("Game flow and scoring")
TF(wave_intro_time, 0.0f, 7.2f,
   "seconds of WAVE n / GET READY before the wave starts")
TF(combo_window, 0.0f, 10.0f,
   "seconds after shooting a crawler in which the next one raises the combo")
TI(combo_max, 1, 99,
   "highest combo multiplier (crawler points are multiplied by it)")
TI(wave_clear_bonus, 0, 100000,
   "points for clearing a wave, times the wave number")
TI(extra_life_every, 0, 10000000,
   "an extra life every this many points (0 = never)")
TI(lives_max, 1, 99,
   "most lives that can be held")
TF(wave_clear_time, 0.0f, 10.0f,
   "seconds of WAVE CLEARED before the next wave")
TF(game_over_input_delay, 0.0f, 10.0f,
   "seconds of GAME OVER before FIRE plays again")

TSECTION("The player and its shots")
TF(player_speed, 0.0f, 3600.0f,
   "the hero's walking speed, units per second")
TF(player_size, 8.0f, 80.0f,
   "the hero's collision square against crystals, units (under a cell, so it fits one-cell gaps)")
TF(player_hit_radius, 1.0f, 400.0f,
   "an enemy whose centre is this close to the hero destroys it, units")
TF(player_fire_cooldown, 0.0f, 2.0f,
   "least seconds between two shots")
TF(shot_speed, 100.0f, 8000.0f,
   "shot speed, units per second (a shot checks for hits every 16 units of its path, so any speed is safe)")
TF(player_dead_time, 0.0f, 6.0f,
   "seconds between the hero blowing up and the next one (or game over)")
TF(player_blink_period, 0.02f, 2.0f,
   "seconds per blink while invulnerable after a respawn")
TF(shot_length, 1.0f, 200.0f,
   "drawn length of a shot, units")
TF(shot_width, 0.5f, 30.0f,
   "drawn width of a shot, units")
TF(shot_brightness, 0.0f, 8.0f,
   "shot brightness (x the neon colour)")

TSECTION("The three craft (one column per craft)")
TFA(ship_speed, 3, 0.1f, 4.0f, "x the hero's speed, per craft", "pruner sickle mattock")
TFA(ship_shot_speed, 3, 0.1f, 4.0f, "x the shot's speed, per craft (below 1: each shot is in flight longer, so it fires less often)", "pruner sickle mattock")
TIA(ship_extra_shots, 3, 0, 8, "extra shots that may be in flight at once, per craft", "pruner sickle mattock")
TFA(ship_hit_radius, 3, 0.1f, 4.0f, "x how near an enemy or a moth must come to destroy the hero, per craft (its size)", "pruner sickle mattock")
TFA(ship_draw_scale, 3, 0.1f, 4.0f, "x the drawn size, per craft", "pruner sickle mattock")
TI(ship_unlock_wave, 1, 999, "the wave whose start unlocks the Mattock (11: Tidelight Reef)")

TSECTION("Feel: screen shake and music")
TF(trauma_decay, 0.0f, 10.0f,
   "how fast screen shake (trauma) fades, per second")
TF(trauma_death, 0.0f, 1.0f,
   "shake when the hero is destroyed")
TF(shake_max, 0.0f, 100.0f,
   "the furthest full shake moves the screen, units")

TSECTION("HUD layout")
TF(hud_large_scale, 0.0f, 5.0f,
   "HUD text scale with the LARGE HUD setting")
TF(hud_strip_height, 0.0f, 200.0f,
   "height of the dark strip behind the top HUD line, units")
TF(hud_strip_alpha, 0.0f, 1.0f,
   "how dark the HUD strip is")
TF(hud_message_size, 4.0f, 200.0f,
   "size of WAVE n / GAME OVER, units")

TSECTION("Backdrop and the vector look")
TF(grid_line_width, 0.0f, 6.0f,
   "width of the lattice lines, units")
TF(backdrop_mote_speed, 0.0f, 200.0f,
   "how fast the backdrop motes rise, units per second (x 0.4..1.4)")
TF(backdrop_mote_sway, 0.0f, 200.0f,
   "how far the motes sway sideways, units")
TF(backdrop_mote_size, 0.0f, 100.0f,
   "mote size, units (x 0.5..1.5)")
TF(backdrop_mote_alpha, 0.0f, 2.0f,
   "mote brightness")
TF(backdrop_mote_margin, 0.0f, 400.0f,
   "motes start and end this far outside the screen, units")
TF(backdrop_field_strength, 0.0f, 1.0f,
   "the backdrop behind the play field, x the menus' (1 = the same)")
TF(firefly_size, 0.0f, 100.0f,
   "a backdrop firefly's glow size, units")
TF(firefly_alpha, 0.0f, 3.0f,
   "a firefly's brightness at the peak of its blink")
TF(firefly_wander, 0.0f, 400.0f,
   "how far a firefly wanders from its home spot, units")
TF(firefly_wander_speed, 0.0f, 5.0f,
   "how fast fireflies wander (radians per second of their wander loops)")
TF(firefly_blink_rate, 0.0f, 5.0f,
   "firefly blinks per second, on average")
TF(spore_fall_speed, 0.0f, 300.0f,
   "how fast the streams of falling spores come down, units per second")
TF(spore_stream_width, 0.0f, 400.0f,
   "how wide a stream of falling spores is, units")
TF(spore_size, 0.0f, 100.0f,
   "a falling spore's size, units")
TF(spore_alpha, 0.0f, 2.0f,
   "a falling spore's brightness")
TF(vector_line_width, 0.5f, 20.0f,
   "line width of the vector shapes (GRAPHICS = VECTORS), units")

TSECTION("The room and its crawlers")
TF(room_cell, 20.0f, 200.0f,
   "the side of one cell of the room, units (32 x 17 cells of 60 fill the screen under the HUD strip)")
TI(enemy_count_base, 1, 40,
   "crawlers in room 1")
TI(enemy_count_per_wave, 0, 16,
   "more crawlers each room after the first")
TI(enemy_count_max, 1, 40,
   "the most crawlers a room holds (the pool holds 40)")
TF(enemy_start_distance, 0.0f, 2000.0f,
   "no crawler starts nearer the hero than this, units")
TF(enemy_speed, 0.0f, 2000.0f,
   "how fast a crawler moves in room 1 on Normal, units per second")
TF(enemy_speed_gain, 0.0f, 10.0f,
   "x how much faster crawlers are when the wave pressure is at its top (1 = twice as fast)")
TF(enemy_wander_time, 0.0f, 10.0f,
   "seconds a crawler goes another way after a wall stops it")
TF(enemy_size, 1.0f, 200.0f,
   "size of a crawler across, units (also its square against the walls)")
TF(enemy_hit_radius, 1.0f, 400.0f,
   "how near a shot's path must pass a crawler's middle to destroy it, units")
TI(score_enemy, 0, 100000,
   "points for a crawler (times the combo)")
TF(trauma_enemy, 0.0f, 1.0f,
   "screen shake added by a destroyed crawler, 0..1")

TSECTION("Generated maps, the camera and the mouse")
TI(map_cols, 16, 128,
   "a generated map: cells across (32 fill the screen)")
TI(map_rows, 12, 72,
   "a generated map: cells down (18 fill the screen)")
TI(map_rooms_base, 1, 24,
   "rooms in a generated map, before one is added for each wave")
/* 4 at least: a room's chest stands one cell in from one corner and its key
 * one cell in from the opposite corner (build_map, world.c). In a room of 3
 * by 3 those are the same cell, and the key would replace the chest. */
TI(map_room_min, 4, 30,
   "a room's smallest side, cells (4 or more: a chest and a key stand in opposite corners)")
TI(map_room_max, 3, 30,
   "a room's biggest side, cells")
TI(map_corridor, 1, 3,
   "how wide the corridors are, cells")
TF(camera_rate, 0.0f, 60.0f,
   "how tightly the camera follows the hero: the share of the distance left that it covers each second")
TF(mouse_aim_hold, 0.0f, 60.0f,
   "seconds the mouse keeps turning the hero after it last moved or clicked")
TI(score_chest, 0, 100000,
   "points for opening a chest")

TSECTION("Things to pick up and use")
TF(speech_time, 0.2f, 20.0f,
   "seconds a line the hero says stays up")
TI(score_gold_chest, 0, 100000,
   "points for opening the locked chest with its key")
TI(inventory_anchor, 0, 8,
   "where the row of carried things sits: 0 top-left .. 8 bottom-right (ui/hud.h)")
TF(inventory_slot, 20.0f, 200.0f,
   "a carried thing's slot: its side, game units")
