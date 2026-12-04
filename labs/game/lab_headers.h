/* =============================================================================
 * game/lab_headers.h: every lab's header, one line each
 *
 * game/lab.h includes this file before it builds the LabState union from
 * game/labs.def, so the union can name each lab's state struct. A new lab
 * adds its line here (HELLO first, then alphabetical, as in labs.def).
 * ============================================================================= */
#pragma once

#include "game/lab_hello.h"
#include "game/lab_bake_text.h"
#include "game/lab_cockpit.h"
#include "game/lab_dialogue.h"
#include "game/lab_doors2d.h"
#include "game/lab_dvec3.h"
#include "game/lab_eyeview.h"
#include "game/lab_far_bodies.h"
#include "game/lab_fog2d.h"
#include "game/lab_jobs.h"
#include "game/lab_journal.h"
#include "game/lab_kepler.h"
#include "game/lab_launch_lines.h"
#include "game/lab_layers.h"
#include "game/lab_noise3d.h"
#include "game/lab_orbit3d.h"
#include "game/lab_ortho_pick.h"
#include "game/lab_particles.h"
#include "game/lab_people2d.h"
#include "game/lab_pointer_stick.h"
#include "game/lab_poly2d.h"
#include "game/lab_rig3d.h"
#include "game/lab_routes.h"
#include "game/lab_save_slots.h"
#include "game/lab_screen_layout.h"
#include "game/lab_script.h"
#include "game/lab_sdffont.h"
#include "game/lab_speedfx.h"
#include "game/lab_sphere3d.h"
#include "game/lab_story_frontend.h"
#include "game/lab_synth.h"
#include "game/lab_theme_face.h"
#include "game/lab_tilemap_minimap.h"
#include "game/lab_title_layout.h"
#include "game/lab_trackpad.h"
#include "game/lab_ui.h"
#include "game/lab_ui_screen.h"
#include "game/lab_vecfont.h"
#include "game/lab_wants_back.h"
