/* =============================================================================
 * game/tuning_list.h: the NAME, RANGE and MEANING of every one of PerDia Orbit's
 * numbers
 *
 * Part of the GAME MANIFEST. The VALUES live in data/tuning.cfg (the one
 * place to change them); tools/bake_tuning.py bakes that file into the
 * build, and a Debug build re-reads it with F7. The engine's own numbers
 * (its menus and screens) are in core/tuning_engine_list.h with defaults.
 *
 *     TF(name, min, max, "what it means")   a float
 *     TI(name, min, max, "what it means")   an int
 *     TFA / TIA(name, count, min, max, "meaning", "column names")
 *                                           a row of 'count' (one per fighter...)
 * The code reads tune.name (tune.craft_shield[SHIP_HEAVY] for a row).
 * Distances are in metres in the world and in game units on the screen
 * (1920 x 1080), times in seconds, angles in radians. min and max are guard
 * rails against typos (the build stops with a message), not design limits.
 *
 * An X-macro list: no #pragma once on purpose (tuning.h and tuning.c each
 * include it with TF and TI defined their own way).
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
TF(wave_intro_time, 0.0f, 10.0f,
   "seconds of WAVE n / GET READY before the foes come")
TF(wave_clear_time, 0.0f, 10.0f,
   "seconds of WAVE CLEAR before the next wave")
TF(game_over_input_delay, 0.0f, 10.0f,
   "seconds of GAME OVER before FIRE plays again")
TF(combo_window, 0.0f, 10.0f,
   "seconds after a kill in which the next one raises the combo")
TI(combo_max, 1, 99,
   "highest combo multiplier (kill points are multiplied by it)")
TI(wave_clear_bonus, 0, 100000,
   "points for clearing a wave, times the wave number")
TI(extra_life_every, 0, 10000000,
   "an extra life every this many points (0 = never)")
TI(lives_max, 1, 99,
   "most lives that can be held")
TF(fighter_dead_time, 0.0f, 10.0f,
   "seconds between the fighter blowing up and the next one (or game over)")
TI(score_raider, 0, 100000,
   "points for a raider (times the combo)")
TI(score_bomber, 0, 100000,
   "points for a bomber (times the combo)")
TI(score_mine, 0, 100000,
   "points for a mine (times the combo)")
TI(score_rock, 0, 100000,
   "points for breaking a rock, times (4 - its size): small ones are worth most")
TI(score_scrub, 0, 10000,
   "points for each hull cell shot clean")
TI(score_cell, 0, 100000,
   "points for docking cells: this times the number docked at once, squared")
TI(ship_unlock_wave, 1, 999,
   "the wave whose start opens the Wasp (its unlock text in game/ship.c names it too)")

TSECTION("The three fighters (one column per fighter)")
TFA(craft_thrust, 3, 10.0f, 4000.0f, "thrust at full throttle, metres per second per second", "lancer wasp bastion")
TFA(craft_top_speed, 3, 10.0f, 4000.0f, "top speed without the afterburner, metres per second", "lancer wasp bastion")
TFA(craft_turn, 3, 0.1f, 4.0f, "x how fast it turns and rolls", "lancer wasp bastion")
TFA(craft_shield, 3, 1.0f, 10000.0f, "shield points", "lancer wasp bastion")
TFA(craft_radius, 3, 1.0f, 100.0f, "what touches it: the radius of its ball, metres", "lancer wasp bastion")
TFA(craft_draw_scale, 3, 0.1f, 4.0f, "x its drawn size (and where its guns sit)", "lancer wasp bastion")
TIA(craft_seekers, 3, 0, 99, "seekers loaded at the start", "lancer wasp bastion")

TSECTION("Flying")
TF(mouse_turn, 0.0f, 0.1f,
   "radians the nose turns per pixel of mouse motion (x MOUSE SPEED)")
TF(turn_rate, 0.0f, 20.0f,
   "radians per second the nose turns with the arrows or the stick pushed all the way")
TF(roll_rate, 0.0f, 20.0f,
   "radians per second it rolls")
TF(turn_max, 0.0f, 100.0f,
   "the fastest the mouse may turn it, radians per second (a flick is no faster)")
TF(slide_share, 0.0f, 2.0f,
   "sliding sideways: x the thrust")
TF(space_drag, 0.0f, 10.0f,
   "share of its speed lost each second (an arcade choice: it coasts to a stop)")
TF(brake_drag, 0.0f, 20.0f,
   "more of the speed lost each second with the brake fully on")
TF(boost_drain, 0.0f, 10.0f,
   "share of the afterburner used per second")
TF(boost_recharge, 0.0f, 10.0f,
   "share of the afterburner regained per second when not in use")
TF(boost_speed, 1.0f, 5.0f,
   "x the top speed with the afterburner lit")
TF(boost_thrust, 0.0f, 5.0f,
   "x the thrust with the afterburner lit")
TF(exhaust_speed, 0.0f, 1000.0f,
   "how fast the exhaust glows leave the tail, metres per second")
TF(fighter_size, 0.5f, 50.0f,
   "the fighters drawn size: metres per unit of its mesh")
TF(spawn_distance, 0.0f, 5000.0f,
   "how far south of the station a fighter starts, metres")
TF(spawn_height, -2000.0f, 2000.0f,
   "how high above the ring a fighter starts, metres")
TF(patrol_radius, 500.0f, 20000.0f,
   "beyond this distance from the station: RETURN TO THE STATION, and a pull home")
TF(patrol_pull, 0.0f, 5000.0f,
   "how hard that pull is, metres per second per second")
TF(crash_speed, 0.0f, 1000.0f,
   "hitting the station or a rock slower than this costs nothing, metres per second")
TF(crash_damage, 0.0f, 100.0f,
   "shield lost per metre per second over that")
TF(crash_damage_max, 0.0f, 10000.0f,
   "the most shield one knock can take")
TF(shield_delay, 0.0f, 30.0f,
   "seconds after a hit before the shield recharges")
TF(shield_recharge, 0.0f, 1000.0f,
   "shield points regained per second")

TSECTION("The camera")
TF(camera_fov, 0.3f, 2.8f,
   "field of view across the screen, radians")
TF(camera_near, 0.05f, 50.0f,
   "the near plane, metres (nearer than this is clipped)")
TF(camera_back, 0.0f, 500.0f,
   "the chase camera: how far behind the fighter, metres")
TF(camera_up, -200.0f, 200.0f,
   "the chase camera: how far above it, metres")
TF(camera_follow, 0.0f, 100.0f,
   "how quickly the chase camera turns after the fighter, per second")
TF(line_ref_depth, 1.0f, 10000.0f,
   "outlines have their set width at this distance, thinner beyond, metres")
TF(fog_start, 0.0f, 100000.0f,
   "things fade from this distance, metres")
TF(fog_end, 1.0f, 100000.0f,
   "and are at their dimmest from this one")
TF(fog_floor, 0.0f, 1.0f,
   "how dim the farthest things get, 0..1")
TF(shake_max, 0.0f, 50.0f,
   "the furthest full screen shake moves the eye, metres")

TSECTION("The station")
TF(station_ring, 100.0f, 5000.0f,
   "the ring: radius of its centre circle, metres")
TF(station_tube, 5.0f, 1000.0f,
   "the ring: radius of its tube, metres")
TF(station_spin, 0.0f, 5.0f,
   "how fast the ring turns, radians per second")
TF(hub_half, 10.0f, 1000.0f,
   "the hub: half its width, metres")
TF(hub_height, 10.0f, 1000.0f,
   "the hub: half its height (the dock is twice this long), metres")
TF(dock_half, 5.0f, 500.0f,
   "the dock: half its width, metres")
TF(spoke_radius, 1.0f, 100.0f,
   "a spokes radius, metres")
TF(swarm_step, 0.05f, 60.0f,
   "seconds between two steps of the swarm")
TF(swarm_chance, 0.0f, 1.0f,
   "the chance a swarm cell takes a neighbour each step")
TF(swarm_gain, 0.0f, 10.0f,
   "x how much likelier that is when the wave pressure is at its top")
TF(swarm_lose_share, 0.01f, 1.0f,
   "the share of the hull the swarm must hold to take the station")
TI(shot_scrub, 0, 10,
   "a shot that hits the swarm clears the cells within this many cells of it")
TI(cell_scrub, 0, 20,
   "each docked cell clears the swarm within this many cells of one of its cells")

TSECTION("Foes")
TF(foe_spawn_radius, 100.0f, 20000.0f,
   "raiders and bombers arrive this far from the station, metres")
TF(foe_spawn_gap, 0.0f, 30.0f,
   "seconds between two foes of a wave arriving")
TF(foe_speed_gain, 0.0f, 10.0f,
   "x how much faster foes fly when the wave pressure is at its top")
TF(foe_bank, 0.0f, 10.0f,
   "how far raiders and bombers lean into their turns (looks only)")
TF(foe_look_ahead, 0.0f, 2000.0f,
   "how far ahead a foe looks for the station, metres")
TF(foe_clearance, 0.0f, 1000.0f,
   "a foe turns away when the station is this near ahead, metres")
TI(raider_base, 0, 40,
   "raiders in wave 1")
TF(raider_per_wave, 0.0f, 20.0f,
   "more raiders each wave (x 0.5 .. 1.5 with the wave pressure)")
TI(raider_hp, 1, 1000,
   "hits a raider takes (a pulse at level 1 is one)")
TF(raider_size, 0.5f, 100.0f,
   "a raiders drawn size: metres per unit of its mesh")
TF(raider_speed, 0.0f, 2000.0f,
   "how fast a raider flies, metres per second")
TF(raider_turn, 0.0f, 50.0f,
   "how quickly a raider turns, per second")
TF(raider_sight, 0.0f, 20000.0f,
   "a raider hunts a fighter nearer than this, metres")
TF(raider_lead, 0.0f, 10.0f,
   "it flies at where the fighter will be this many seconds on")
TF(raider_close, 0.0f, 2000.0f,
   "nearer than this it breaks away, metres")
TF(raider_fire_range, 0.0f, 10000.0f,
   "it fires at a fighter nearer than this, metres")
TF(raider_fire_cone, 0.0f, 3.2f,
   "and within this angle of its nose, radians")
TF(raider_fire_gap, 0.0f, 30.0f,
   "seconds between its shots on wave 1")
TF(raider_fire_gain, 0.0f, 10.0f,
   "x how much faster it fires when the wave pressure is at its top")
TF(raider_aim_spread, 0.0f, 1.0f,
   "how far off a raiders aim may be, radians (0: every bolt on the lead)")
TF(bolt_speed, 10.0f, 10000.0f,
   "a raiders bolt: speed, metres per second")
TF(bolt_life, 0.1f, 30.0f,
   "a bolt: seconds it flies")
TF(bolt_damage, 0.0f, 1000.0f,
   "shield a bolt takes")
TF(ram_damage, 0.0f, 1000.0f,
   "shield lost when a raider or bomber flies into the fighter")
TI(bomber_first_wave, 1, 999,
   "the first wave with bombers")
TI(bomber_base, 0, 40,
   "bombers in that wave")
TF(bomber_per_wave, 0.0f, 20.0f,
   "more each wave after it (x 0.5 .. 1.5 with the wave pressure)")
TI(bomber_hp, 1, 1000,
   "hits a bomber takes")
TF(bomber_size, 0.5f, 100.0f,
   "a bombers drawn size: metres per unit of its mesh")
TF(bomber_speed, 0.0f, 2000.0f,
   "how fast a bomber flies, metres per second")
TF(bomber_turn, 0.0f, 50.0f,
   "how quickly a bomber turns, per second")
TI(bomber_seeds, 1, 20,
   "swarm cells a bomber seeds round where it strikes")
TI(mine_first_wave, 1, 999,
   "the first wave with mines")
TI(mine_base, 0, 40,
   "mines in that wave")
TI(mine_per_wave, 0, 20,
   "more each wave after it")
TI(mine_hp, 1, 1000,
   "hits a mine takes")
TF(mine_size, 0.5f, 100.0f,
   "a mines drawn size: metres per unit of its mesh")
TF(mine_drift, 0.0f, 500.0f,
   "how fast mines drift, metres per second")
TF(mine_trigger, 0.0f, 2000.0f,
   "a mine arms when the fighter comes this near, metres")
TF(mine_fuse, 0.0f, 10.0f,
   "and blows this many seconds later")
TF(mine_blast, 0.0f, 2000.0f,
   "its blast reaches this far, metres")
TF(mine_damage, 0.0f, 1000.0f,
   "shield its blast takes at its middle (less farther out)")

TSECTION("Rocks and loot")
TI(rock_count, 0, 32,
   "rocks in the field (a new one comes in when it falls to half)")
TF(rock_size, 1.0f, 500.0f,
   "a rocks radius per size (sizes 1 to 3), metres")
TI(rock_hp, 1, 100,
   "hits a rock takes, per size")
TF(rock_drift, 0.0f, 500.0f,
   "how fast rocks drift, metres per second")
TF(rock_tumble, 0.0f, 10.0f,
   "how fast a big rock tumbles, radians per second (smaller ones faster)")
TF(rock_split_speed, 0.0f, 500.0f,
   "how fast the pieces of a broken rock fly apart, metres per second")
TF(rock_bounce, 0.0f, 2.0f,
   "how much a fighter bounces off a rock")
TF(cell_chance, 0.0f, 1.0f,
   "the chance the smallest rock leaves a power cell")
TF(crate_chance, 0.0f, 1.0f,
   "the chance a raider or bomber leaves a weapon crate")
TF(pickup_life, 1.0f, 300.0f,
   "seconds a cell or crate stays out there")
TF(pickup_pull, 0.0f, 2000.0f,
   "within this distance it is drawn to the fighter, metres")
TF(pickup_pull_speed, 0.0f, 5000.0f,
   "how hard, metres per second per second")
TF(pickup_reach, 0.0f, 200.0f,
   "touching distance, metres (plus the fighters radius)")
TF(cell_size, 0.5f, 100.0f,
   "a cells drawn size, metres per unit of its mesh")
TF(crate_size, 0.5f, 100.0f,
   "a crates drawn size, metres per unit of its mesh")
TI(cargo_max, 1, 12,
   "cells the cargo bay holds")
TF(cargo_slot, 8.0f, 200.0f,
   "a cargo slot on the HUD, units")
TF(radio_time, 0.0f, 30.0f,
   "seconds a line of the stations radio shows")

TSECTION("Weapons")
TI(weapon_levels, 1, 9,
   "the top level of a weapon (crates raise it when full)")
TIA(weapon_capacity, 4, 0, 999, "rounds a weapon holds (the pulse never runs out)", "pulse fan seeker flak")
TIA(crate_rounds, 4, 0, 999, "rounds a crate brings", "pulse fan seeker flak")
TF(shot_radius, 0.1f, 50.0f,
   "the ball swept along a shots path to find what it hits, metres")
TF(pulse_speed, 10.0f, 10000.0f,
   "a pulse: speed, metres per second")
TF(pulse_life, 0.05f, 10.0f,
   "a pulse: seconds it flies")
TF(pulse_gap, 0.02f, 5.0f,
   "seconds between pulses")
TI(fan_pellets, 1, 20,
   "pellets in a fan at level 1 (one more each level)")
TF(fan_spread, 0.0f, 3.0f,
   "how wide the fan is, radians")
TF(fan_speed, 10.0f, 10000.0f,
   "a pellet: speed, metres per second")
TF(fan_life, 0.05f, 10.0f,
   "a pellet: seconds it flies")
TF(fan_gap, 0.02f, 5.0f,
   "seconds between fans")
TF(seeker_speed, 10.0f, 10000.0f,
   "a seeker: speed, metres per second")
TF(seeker_turn, 0.0f, 50.0f,
   "how quickly a seeker turns after its foe, per second")
TF(seeker_life, 0.1f, 30.0f,
   "a seeker: seconds it flies")
TI(seeker_damage, 1, 1000,
   "hits a seeker does, per level")
TF(seeker_gap, 0.02f, 5.0f,
   "seconds between seekers")
TF(flak_speed, 10.0f, 10000.0f,
   "a flak shell: speed, metres per second")
TF(flak_life, 0.1f, 30.0f,
   "a flak shell: seconds it flies at most")
TF(flak_range, 1.0f, 10000.0f,
   "with no lock it bursts this far out, metres")
TF(flak_radius, 1.0f, 1000.0f,
   "everything within this of the burst is hit, metres")
TI(flak_damage, 1, 1000,
   "hits a burst does at level 1 (one more each level)")
TF(flak_gap, 0.02f, 5.0f,
   "seconds between shells")
TF(lock_cone, 0.0f, 3.2f,
   "the lock picks a foe within this angle of the nose, radians")
TF(lock_range, 1.0f, 20000.0f,
   "and nearer than this, metres")
TF(lock_time, 0.0f, 10.0f,
   "seconds it must be held to lock")
TF(aim_assist, 0.0f, 1.0f,
   "with AIM HELP the pulse leans towards a locked foe within this angle, radians")

TSECTION("Feel: screen shake")
TF(trauma_decay, 0.0f, 10.0f,
   "how fast screen shake fades, per second")
TF(trauma_death, 0.0f, 1.0f,
   "shake when the fighter is destroyed")
TF(trauma_hit, 0.0f, 1.0f,
   "shake when the shield takes a hit")
TF(trauma_kill, 0.0f, 1.0f,
   "shake when a foe is destroyed")
TF(trauma_mine, 0.0f, 1.0f,
   "shake when a mine blows")
TF(trauma_seed, 0.0f, 1.0f,
   "shake when a bomber reaches the ring")

TSECTION("HUD layout (anchors: 0 top left 1 top centre 2 top right 3 middle left 4 centre 5 middle right 6 bottom left 7 bottom centre 8 bottom right)")
TF(hud_large_scale, 0.0f, 5.0f,
   "HUD text scale with the LARGE HUD setting")
TF(hud_strip_height, 0.0f, 200.0f,
   "height of the dark strip behind the top HUD line, units")
TF(hud_strip_alpha, 0.0f, 1.0f,
   "how dark the HUD strip is")
TF(hud_message_size, 4.0f, 200.0f,
   "size of WAVE n / GAME OVER, units")
TI(hud_status_anchor, 0, 8,
   "where the shield, afterburner, speed and cargo sit")
TI(hud_rack_anchor, 0, 8,
   "where the weapon rack sits")
TI(hud_radar_anchor, 0, 8,
   "where the radar sits")
TF(radar_size, 20.0f, 400.0f,
   "the radars radius, units")
TF(radar_range, 100.0f, 50000.0f,
   "the radars reach, metres (farther things sit on its rim)")
TF(aim_distance, 10.0f, 10000.0f,
   "the gun sight shows where the nose points this far ahead, metres")
TF(arrow_ring_x, 0.0f, 960.0f,
   "arrows to bombers off the screen: how far across from the middle, units")
TF(arrow_ring_y, 0.0f, 540.0f,
   "and how far up or down")

TSECTION("The sky and the menus")
TF(sky_distance, 1000.0f, 1000000.0f,
   "how far off the planet and the stars are drawn, metres")
TF(planet_size, 0.01f, 0.9f,
   "the planets radius, x that distance")
TF(dust_box, 10.0f, 5000.0f,
   "one mote of dust in each box this big round the eye, metres")
TF(dust_streak, 0.0f, 1.0f,
   "a motes streak: this many seconds of the fighters motion")
TF(menu_orbit_speed, 0.0f, 1.0f,
   "the menus camera: how fast it circles the station, radians per second")
TF(menu_orbit_radius, 100.0f, 20000.0f,
   "how far out, metres")
TF(menu_orbit_height, -5000.0f, 5000.0f,
   "how high, metres")
TF(menu_look_height, -5000.0f, 5000.0f,
   "how far above the station it looks, metres (the station sits low under the menus)")
