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
   "seconds after shooting an enemy in which the next one raises the combo")
TI(combo_max, 1, 99,
   "highest combo multiplier (enemy points are multiplied by it)")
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
   "the figure's walking speed, units per second")
TF(player_size, 8.0f, 400.0f,
   "the figure's collision square against crystals, units (under a cell, so it fits one-cell gaps)")
TF(player_edge_margin, 0.0f, 200.0f,
   "how close the figure's centre may get to the left, right and bottom edges, units (its drawn half-size, so it stays on screen)")
TF(player_hit_radius, 1.0f, 400.0f,
   "an enemy whose centre is this close to the figure destroys it, units")
TF(player_fire_cooldown, 0.0f, 2.0f,
   "least seconds between two shots")
TF(shot_speed, 100.0f, 8000.0f,
   "shot speed, units per second (a shot checks for hits every 16 units of its path, so any speed is safe)")
TF(player_dead_time, 0.0f, 6.0f,
   "seconds between the figure blowing up and the next one (or game over)")
TF(player_blink_period, 0.02f, 2.0f,
   "seconds per blink while invulnerable after a respawn")
TF(shot_length, 1.0f, 200.0f,
   "drawn length of a shot, units")
TF(shot_width, 0.5f, 30.0f,
   "drawn width of a shot, units")
TF(shot_brightness, 0.0f, 8.0f,
   "shot brightness (x the neon colour)")

TSECTION("The three craft (one column per craft)")
TFA(ship_speed, 3, 0.1f, 4.0f, "x the figure's speed, per craft", "pruner sickle mattock")
TFA(ship_shot_speed, 3, 0.1f, 4.0f, "x the shot's speed, per craft (below 1: each shot is in flight longer, so it fires less often)", "pruner sickle mattock")
TIA(ship_extra_shots, 3, 0, 8, "extra shots that may be in flight at once, per craft", "pruner sickle mattock")
TFA(ship_hit_radius, 3, 0.1f, 4.0f, "x how near an enemy or a moth must come to destroy the figure, per craft (its size)", "pruner sickle mattock")
TFA(ship_draw_scale, 3, 0.1f, 4.0f, "x the drawn size, per craft", "pruner sickle mattock")
TI(ship_unlock_wave, 1, 999, "the wave whose start unlocks the Mattock (11: Tidelight Reef)")

TSECTION("Feel: screen shake and music")
TF(trauma_decay, 0.0f, 10.0f,
   "how fast screen shake (trauma) fades, per second")
TF(trauma_death, 0.0f, 1.0f,
   "shake when the figure is destroyed")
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

TSECTION("The land and gravity")
TF(gravity, 0.0f, 20000.0f,
   "how hard everything is pulled down, units per second squared")
TF(fall_speed_max, 0.0f, 10000.0f,
   "the fastest anything falls, units per second")
TF(ground_base, 0.0f, 1000.0f,
   "how high the flat land is above the bottom of the screen, units")
TF(ground_max_climb, 0.0f, 20.0f,
   "the steepest slope that is walked up: rise per unit of run (1 = 45 degrees); steeper is a wall")
TF(ground_snap, 0.0f, 100.0f,
   "walking downhill, feet stay on the land if it is at most this far below them, units")
TF(player_jump_speed, 0.0f, 10000.0f,
   "the figure's upward speed when a jump starts, units per second (height = speed squared / twice the gravity)")
TF(player_stride, 0.0f, 1.0f,
   "how fast the figure's legs swing: radians of a step for each unit walked")

TSECTION("Enemies and waves")
TI(enemy_count_base, 1, 48,
   "enemies in wave 1")
TI(enemy_count_per_wave, 0, 16,
   "more enemies each wave after the first")
TI(enemy_count_max, 1, 48,
   "the most enemies a wave brings (the pool holds 48)")
TF(enemy_spawn_gap, 0.0f, 10.0f,
   "seconds between two enemies arriving")
TF(enemy_speed_gain, 0.0f, 10.0f,
   "x how much faster enemies are when the wave pressure is at its top (1 = twice as fast)")
TF(enemy_hit_radius, 1.0f, 400.0f,
   "how near a shot's path must pass an enemy's middle to destroy it, units")
TF(walker_speed, 0.0f, 2000.0f,
   "how fast a walker walks in wave 1 on Normal, units per second")
TF(walker_jump_speed, 0.0f, 10000.0f,
   "a walker's upward speed when it jumps a wall, units per second")
TF(walker_size, 1.0f, 400.0f,
   "height of a walker, units")
TI(flyer_first_wave, 1, 999,
   "the first wave that brings flyers")
TF(flyer_share, 0.0f, 1.0f,
   "the chance that an enemy of such a wave is a flyer, 0..1")
TF(flyer_speed, 0.0f, 2000.0f,
   "how fast a flyer flies in wave 1 on Normal, units per second")
TF(flyer_bob, 0.0f, 1000.0f,
   "how fast a flyer bobs up and down at the most, units per second")
TF(flyer_bob_speed, 0.0f, 30.0f,
   "speed of that bob, radians per second")
TF(flyer_size, 1.0f, 400.0f,
   "height of a flyer, units")
TI(score_walker, 0, 100000,
   "points for a walker (times the combo)")
TI(score_flyer, 0, 100000,
   "points for a flyer (times the combo)")
TF(trauma_enemy, 0.0f, 1.0f,
   "screen shake added by a destroyed enemy, 0..1")

TSECTION("Pickups and timed weapons")
TF(pickup_chance, 0.0f, 1.0f,
   "the chance that a shot enemy leaves a pickup, 0..1")
TF(pickup_life, 0.0f, 120.0f,
   "seconds a pickup lies there before it fades (it blinks in its last two)")
TF(pickup_pop, 0.0f, 5000.0f,
   "how fast a pickup pops up out of the enemy, units per second")
TF(pickup_radius, 1.0f, 400.0f,
   "how near the figure must come to take a pickup, units")
TF(pickup_size, 1.0f, 400.0f,
   "width of a pickup, units")
TI(score_pickup, 0, 100000,
   "points for a + pickup")
TF(weapon_time, 0.0f, 120.0f,
   "seconds a SPREAD or RAPID weapon lasts")
TF(spread_angle, 0.0f, 1.6f,
   "SPREAD: how far its side shots leave the gun's direction, radians (0.26 = 15 degrees)")
TF(rapid_cooldown, 0.05f, 1.0f,
   "RAPID: x the time between shots")
TI(rapid_extra_shots, 0, 24,
   "RAPID: more aimed shots in flight at once")

TSECTION("The world: generated land and the camera")
TF(player_start_x, 0.0f, 100000.0f,
   "where in the world the figure starts, units from its left end (the first 640 are always flat)")
TF(land_spacing, 4.0f, 200.0f,
   "the distance between two points of the land, units (a chunk is 32 of them)")
TF(land_hill_height, 0.0f, 600.0f,
   "the tallest hill, units (gentle sides: walked over)")
TF(land_plateau_height, 0.0f, 600.0f,
   "the tallest plateau, units (steep sides: keep it under the jump height)")
TF(land_gap_width, 0.0f, 2000.0f,
   "the widest pool of water, units (keep it under the jump length)")
TF(land_water_depth, 0.0f, 2000.0f,
   "how deep the pools are, units")
TF(land_flat_weight, 0.0f, 100.0f,
   "how often a chunk of land is flat (a weight: 2 comes twice as often as 1)")
TF(land_hill_weight, 0.0f, 100.0f,
   "how often a chunk has a hill")
TF(land_plateau_weight, 0.0f, 100.0f,
   "how often a chunk has a plateau")
TF(land_pool_weight, 0.0f, 100.0f,
   "how often a chunk has a pool of water")
TF(land_bridge_chance, 0.0f, 1.0f,
   "the share of pools that have a bridge, 0..1")
TF(camera_rate, 0.0f, 60.0f,
   "how tightly the camera follows the figure: the share of the distance left that it covers each second")
TF(camera_lead, 0.0f, 960.0f,
   "how far ahead of the figure the camera looks, the way the gun points, units")
TF(enemy_spawn_margin, 0.0f, 2000.0f,
   "how far outside the view an enemy arrives, units")
TF(mouse_aim_hold, 0.0f, 60.0f,
   "seconds the mouse keeps aiming the gun after it last moved or clicked")

TSECTION("Objects, the view and where the HUD sits")
TF(camera_zoom, 0.25f, 2.0f,
   "how big the world is drawn: 1 = life size; 0.75 shows a third more of it each way (more room, smaller figures)")
TF(crate_chance, 0.0f, 1.0f,
   "the share of flat chunks of land with a crate on them, 0..1")
TF(crate_size, 8.0f, 400.0f,
   "width and height of a crate, units (keep it under the jump height)")
TF(crate_pickup_chance, 0.0f, 1.0f,
   "the chance that a broken crate holds a pickup, 0..1")
TI(score_crate, 0, 100000,
   "points for breaking a crate")
TF(platform_chance, 0.0f, 1.0f,
   "the share of flat chunks (and of pools without a bridge) with a floating platform, 0..1")
TF(platform_height, 0.0f, 800.0f,
   "how far above the flat land a platform floats, units (to its middle; keep it under the jump height)")
TF(platform_width, 8.0f, 1000.0f,
   "width of a platform, units")
TF(platform_thickness, 2.0f, 200.0f,
   "thickness of a platform, units")
TF(tree_size, 1.0f, 200.0f,
   "one unit of the tree shape in game units (a tree is about 5 units tall)")
TI(hud_score_anchor, 0, 8,
   "where the score sits: 0 top-left, 1 top-centre, 2 top-right, 3 middle-left, 4 centre, 5 middle-right, 6 bottom-left, 7 bottom-centre, 8 bottom-right")
TI(hud_hiscore_anchor, 0, 8,
   "where the hi-score sits (the same nine places)")
TI(hud_wave_anchor, 0, 8,
   "where the wave and the lives sit (the same nine places)")
