/* =============================================================================
 * tests/test_labs.c: every lab, and the World that moves between them,
 * run headless
 *
 * The checks of test_every_lab cover EVERY lab of game/labs.def with no
 * line added here: each lab is started, played by its own bot for ten
 * seconds of ticks, played again from the same seed (the two states must be
 * the same, byte for byte: the rules are pure) and drawn into a collecting
 * renderer (render/renderer.h: no window, no GPU) that must not overflow.
 * A lab may add checks of its own in a test function of its own below
 * (named test_lab_<name>, called from main), or in the engine's tests of
 * the feature it shows.
 *
 * The big things (a LabRun holds a whole LabState, a World more, a
 * Renderer its run list) are 'static': too big for the stack.
 * ============================================================================= */

#include "test_common.h"
#include "labs_test.h"   /* LabRun, run_lab, draw_lab: shared with test_labs_interface.c */

#include <SDL3/SDL.h>
#include "audio/sound_events.h"
#include "core/tuning.h"
#include "baked/lab_bake_text.h"   /* the BAKE TEXT lab's text, written by the build */
#include "game/demo_bot.h"
#include "physics/poly2d.h"
#include "states/launch_lines.h"   /* the LAUNCH LINES lab's checks */
#include "states/state.h"   /* howto_*: the HOW TO PLAY pages */
#include "render/vecfont.h"   /* vecfont_drawable */
#include "ui/theme.h"         /* the THEME FACE lab leaves the theme as it was */

/* Every word the game puts on screen has a glyph of its own in the vector
 * font: printable ASCII (render/vecfont.h). A control character would draw
 * nothing and a byte past ASCII (an accented letter) a '?'. */
static bool drawable(const char *s)
{
    return vecfont_drawable(s);
}

/* The list itself: words, names found again, ids that wrap. */
static void test_list_of_labs(void)
{
    CHECK(LAB_COUNT > 0 && lab_find("no such lab") == LAB_COUNT && lab_find(NULL) == LAB_COUNT);
    for (int i = 0; i < LAB_COUNT; i++) {
        const LabInfo *info = lab_info(i);
        CHECK(drawable(info->title) && drawable(info->line) && info->title[0] != '\0');
        if (!drawable(info->title) || !drawable(info->line)) fprintf(stderr, "  in lab %s\n", info->name);
        CHECK(lab_find(info->name) == (LabId)i);   /* found again, so no two share a name */
    }
    CHECK(lab_step((LabId)0, -1) == (LabId)(LAB_COUNT - 1) && lab_step((LabId)(LAB_COUNT - 1), 1) == (LabId)0);
}

/* Every lab: no crash, the same bytes from the same seed, a frame that
 * fits, and a draw that only reads: after drawing 'a', its state is still
 * byte for byte the state of 'b', which was not drawn. */
static void test_every_lab(void)
{
    static LabRun a, b;
    for (int i = 0; i < LAB_COUNT; i++) {
        const LabId id = (LabId)i;
        const char *name = lab_info(id)->name;
        run_lab(&a, id, 1234, LAB_TEST_TICKS);
        run_lab(&b, id, 1234, LAB_TEST_TICKS);
        const bool same = same_bytes(&a.state, &b.state, sizeof a.state) && same_bytes(&a.rng, &b.rng, sizeof a.rng);
        CHECK(same && a.events_seen == b.events_seen);
        CHECK(a.events_dropped == 0);
        const RendererStats stats = draw_lab(id, &a.state);
        CHECK(stats.vertices > 0 && stats.dropped == 0);
        const bool only_read = !same || same_bytes(&a.state, &b.state, sizeof a.state);   /* (if they already differed, that is the failure above) */
        CHECK(only_read);
        if (!same || !only_read || a.events_dropped != 0 || stats.vertices == 0 || stats.dropped != 0) fprintf(stderr, "  in lab %s\n", name);
    }
}

/* The HELLO lab's own checks: FIRE recolours, MOVE turns the cube. A new
 * lab's own test function looks like this one. */
static void test_lab_hello(void)
{
    static LabRun run;
    run_lab(&run, LAB_HELLO, 1, LAB_TEST_TICKS);
    const LabHello *s = &run.state.hello;
    CHECK(s->presses > 0 && run.events_seen == s->presses);   /* one ping a press */
    /* The bot taps FIRE every 50 ticks, from tick 0; each tap is one press. */
    CHECK(s->presses == (LAB_TEST_TICKS + 49) / 50);
    /* The cube turned (the bot holds MOVE) and its angles stay within a turn. */
    CHECK(s->cube_yaw != 0.6f && SDL_fabsf(s->cube_yaw) <= 2.0f * SDL_PI_F && SDL_fabsf(s->cube_pitch) <= 2.0f * SDL_PI_F);
}

/* THEME FACE: FIRE steps the look round its four; drawing leaves the
 * theme in use as it was. */
static void test_lab_theme_face(void)
{
    static LabRun run;
    run_lab(&run, LAB_THEME_FACE, 1, LAB_TEST_TICKS);
    const LabThemeFace *s = &run.state.theme_face;
    CHECK(s->presses == (LAB_TEST_TICKS + 119) / 120 && s->look == s->presses % LAB_THEME_FACE_LOOKS);
    const UiTheme before = *ui_theme();
    (void)draw_lab(LAB_THEME_FACE, &run.state);
    CHECK(ui_theme()->face == before.face && ui_theme()->layer == before.layer);
}

/* PEOPLE2D: over a whole day of the town, everyone keeps the schedule
 * (four arrivals each, after the six at the start), nobody is ever blocked
 * (every stop has room for its body), and the bot's goal walker reaches
 * goal after goal. */
static void test_lab_people2d(void)
{
    static LabRun run;
    run_lab(&run, LAB_PEOPLE2D, 1, 60 * 150);   /* the lab's day is 144 seconds */
    const LabPeople2d *s = &run.state.people2d;
    CHECK(s->blocked == 0);
    CHECK(s->arrivals >= 6 + 6 * 4);
    CHECK(s->goals_reached >= 10);
    CHECK(s->day == 2);
}

/* The SCRIPT lab: its scene parses, and the bot pages, chooses both
 * options on alternate laps, does the goal and goes round the loop. */
static void test_lab_script(void)
{
    static LabRun run;
    run_lab(&run, LAB_SCRIPT, 1, LAB_TEST_TICKS);
    const LabScript *s = &run.state.script;
    CHECK(s->parsed);
    CHECK(s->lines_said >= 4 && s->choices_made >= 2 && s->goals_done >= 1);
    CHECK(s->beeps >= 2 && run.events_seen == s->beeps);   /* one ping a beep */
    CHECK(s->flags[0] >= 3);   /* 'laps', the first flag the scene names: three laps or more */
    CHECK(s->run.state != SCRIPT_STATE_IDLE && !script_run_finished(&s->run));
}

/* The DIALOGUE lab: its scene parses, and the bot types, skips, pages the
 * long line, picks both options on alternate laps and goes round the loop. */
static void test_lab_dialogue(void)
{
    static LabRun run;
    run_lab(&run, LAB_DIALOGUE, 1, LAB_TEST_TICKS * 4);
    const LabDialogue *s = &run.state.dialogue;
    CHECK(s->parsed && s->dlg.active);
    CHECK(s->presses >= 10 && s->choices >= 2 && s->sounds >= 2);
    CHECK(s->max_page >= 1);   /* the long line took a second page */
    CHECK(run.events_dropped == 0 && run.events_seen > s->sounds);   /* typing blips and the sounds */
}

/* The DOORS2D lab: the bot bumps the locked door, takes the key and tours
 * the rooms (into the vault within the ten seconds); the square never
 * leaves its room. */
static void test_lab_doors2d(void)
{
    static LabRun run;
    run_lab(&run, LAB_DOORS2D, 1, LAB_TEST_TICKS);
    const LabDoors2d *s = &run.state.doors2d;
    CHECK(s->bumps == 1 && s->key_taken && s->trips >= 3);
    CHECK(s->places.door_count == 4 && s->places.dropped == 0);
    const Place2 *p = &s->places.places[s->trip.place];
    CHECK(s->pos.x >= p->lo.x && s->pos.x <= p->hi.x && s->pos.y >= p->lo.y && s->pos.y <= p->hi.y);
    /* Longer: it keeps touring (a door every two seconds or so), never told twice. */
    run_lab(&run, LAB_DOORS2D, 1, LAB_TEST_TICKS * 4);
    CHECK(s->trips >= 12 && s->bumps == 1);
}

/* The SAVE SLOTS lab's own checks: one round of its bot (25 steps of 30
 * ticks) saves three slots, damages the third, has that load refused and
 * loads the other two back, then clears the second. */
static void test_lab_save_slots(void)
{
    static LabRun run;
    run_lab(&run, LAB_SAVE_SLOTS, 1, 25 * 30);
    const LabSaveSlots *s = &run.state.save_slots;
    CHECK(s->saves == 3 && s->loads == 2 && s->refused == 1);
    CHECK(s->summary[0].status == SLOT_OK && s->summary[1].status == SLOT_EMPTY && s->summary[2].status == SLOT_DAMAGED);
    CHECK(SDL_strcmp(s->summary[0].label, "LAMP LIT") == 0 && SDL_strcmp(s->summary[0].scene, "cellar") == 0);
    CHECK(slot_latest(s->summary, LAB_SLOT_COUNT) == 0);   /* the only sound slot left: Continue */
    /* The last load was the second slot's: dark, three coins, the door open. */
    CHECK(s->lamp == 0 && s->coins == 3 && s->door == 1);
    /* The first slot's text reads back whole, its values by name. */
    SlotData d;
    REQUIRE(slot_decode(&d, s->text[0], 1) == SLOT_OK);
    CHECK(slot_data_get(&d, "lamp", -1) == 1 && slot_data_get(&d, "coins", -1) == 2 && slot_data_get(&d, "door", -1) == 0);
}

/* COCKPIT: the bot opens the throttle (the speed rises), rolls (the craft
 * turns and the frame leans), changes the look twice in ten seconds (a ping
 * each), and every look draws within the batch. */
static void test_lab_cockpit(void)
{
    static LabRun run;
    run_lab(&run, LAB_COCKPIT, 1, 40);   /* rolling right: the frame leans clockwise */
    const LabCockpit *s = &run.state.cockpit;
    CHECK(s->roll > 0.0f && s->sway > 0.0f);
    run_lab(&run, LAB_COCKPIT, 1, LAB_TEST_TICKS);
    CHECK(s->throttle > 0.5f && s->speed > 100.0f && s->yaw != 0.0f);
    CHECK(s->presses == 2 && s->style == 2 && run.events_seen == 2);
    LabState copy = run.state;
    for (int k = 0; k < 3; k++) {
        copy.cockpit.style = k;
        CHECK(draw_lab(LAB_COCKPIT, &copy).dropped == 0);
    }
}

/* The LAUNCH LINES lab: FIRE and ALT step through the sources, one ping a
 * switch; and the labs' own hook gives the bench its two lines, with no
 * shot stats (states/launch_lines.h, labs_launch_lines in game/ship.c). */
static void test_lab_launch_lines(void)
{
    static LabRun run;
    run_lab(&run, LAB_LAUNCH_LINES, 1, LAB_TEST_TICKS);
    const LabLaunchLines *s = &run.state.launch_lines;
    CHECK(s->switches > 0 && run.events_seen == s->switches);
    /* FIRE every 90 ticks from 0, ALT at 200 in every 400: */
    const int fires = (LAB_TEST_TICKS + 89) / 90, alts = (LAB_TEST_TICKS + 199) / 400;
    CHECK(s->switches == fires + alts);
    CHECK(s->source == ((fires - alts) % 4 + 4) % 4);
    char lines[LAUNCH_LINES_MAX][LAUNCH_LINE_LEN];
    CHECK(launch_lines_for(SHIP_BALANCED, lines, LAUNCH_LINES_MAX) == 2);
    CHECK(SDL_strncmp(lines[0], "LABS ON THE BENCH", 17) == 0 && SDL_strstr(lines[0], "SHOT") == NULL);
    CHECK(drawable(lines[0]) && drawable(lines[1]));
    CHECK(launch_lines_for(SHIP_BALANCED, lines, 1) == 1);   /* room for one: the first */
}

/* The POLY2D lab's own checks: the bot runs into shapes and is pushed out
 * of them, FIRE changes its shape, the pointer lights shapes. */
static void test_lab_poly2d(void)
{
    static LabRun run;
    run_lab(&run, LAB_POLY2D, 1, LAB_TEST_TICKS);
    const LabPoly2d *s = &run.state.poly2d;
    CHECK(s->bumps >= 3);       /* the bot heads for a new obstacle every 3 s */
    CHECK(s->kind == 1);        /* one FIRE tap, at tick 399 */
    CHECK(run.events_seen == s->bumps + 1);   /* a ping a contact, and one for the tap */
    /* It stayed on the screen, its turn within one turn. */
    CHECK(s->pos.x >= 80.0f && s->pos.x <= 1840.0f && s->pos.y >= 170.0f && s->pos.y <= 920.0f);
    CHECK(SDL_fabsf(s->angle) <= 2.0f * SDL_PI_F);
    /* The pointer's shape matches poly2_contains on the player's own. */
    Poly2 me;
    poly2_triangle(&me, s->pos, s->angle, 70.0f, 42.0f, 45.5f);   /* the lab's triangle, its size */
    CHECK((s->hover == LAB_POLY2D_OBSTACLES) == poly2_contains(&me, s->mouse));
}

/* The DVEC3 lab: the bot switched the drawing and flew far enough for the
 * origin to rebase; the eye stays within the reach of the origin; the
 * camera, a billion metres out, still moves by fractions of a metre. */
static void test_lab_dvec3(void)
{
    static LabRun run;
    run_lab(&run, LAB_DVEC3, 1, LAB_TEST_TICKS);
    const LabDvec3 *s = &run.state.dvec3;
    CHECK(s->toggles == LAB_TEST_TICKS / 180 && run.events_seen == s->toggles);   /* one switch, one ping, every 3 s */
    CHECK(s->origin.rebases > 0 && dvec3_distance(s->cam, s->origin.at) <= s->origin.reach);
    CHECK(SDL_fabs(s->cam.x) > 9.0e8 && dvec3_distance(s->cam, s->prev_cam) > 0.0);
}

/* The KEPLER lab's own checks: the periods obey the third law, the bot
 * launches probes and they fall into the planets' and moons' wells. */
static void test_lab_kepler(void)
{
    static LabRun run;
    run_lab(&run, LAB_KEPLER, 1, LAB_TEST_TICKS * 6);
    const LabKepler *s = &run.state.kepler;
    CHECK(s->launches >= 2 && s->well_visits > 0 && s->well_changes >= s->well_visits);
    CHECK(s->sim_time > 60.0);   /* the bot ran the time faster than real time */
    for (int i = 1; i < LAB_KEPLER_BODIES; i++) CHECK(s->orbits[i].period > 0.0);
    CHECK(SDL_fabs(kepler_mu_for(&s->orbits[1]) - kepler_mu_for(&s->orbits[2])) < 1e-9);   /* both round the star */
}

/* The ORBIT 3D lab's own checks: the stepped body stays on its clock
 * ghost, the bot pushes the craft both ways, and the craft passes through
 * the soft edge into the full shadow without striking the planet. */
static void test_lab_orbit3d(void)
{
    static LabRun run;
    run_lab(&run, LAB_ORBIT3D, 1, LAB_TEST_TICKS);
    const LabOrbit3d *s = &run.state.orbit3d;
    CHECK(s->worst_drift < 0.05 && s->worst_drift >= 0.0);   /* a twentieth of a pixel, 250 out (about 0.02) */
    CHECK(s->push_ticks > 0 && s->shadow_ticks > 0 && s->penumbra_ticks > 0 && s->restarts == 0);
    CHECK(dvec3_length(s->craft.pos) > 110.0);
}

/* The EYEVIEW lab's own checks: the bot walks its loop round the middle
 * of the shapes (never into one), FIRE cycles the fog, and the readout
 * names shapes ahead. */
static void test_lab_eyeview(void)
{
    static LabRun run;
    enum { TICKS = LAB_TEST_TICKS * 3 };
    run_lab(&run, LAB_EYEVIEW, 1, TICKS);
    const LabEyeview *s = &run.state.eyeview;
    CHECK(s->presses == (TICKS + 199) / 400 && run.events_seen == s->presses);   /* a tap at 200, 600, ... */
    CHECK(s->fog == s->presses % 3);
    CHECK(s->laps >= 1);
    CHECK(s->ahead >= -1 && s->ahead < LAB_EYEVIEW_SHAPES);
    CHECK(s->pos.x > 700.0f && s->pos.x < 1220.0f && s->pos.y > 360.0f && s->pos.y < 570.0f);   /* on its loop */
}

/* TRACKPAD: the bot's swipes pan the map, its pinches zoom it, FIRE puts
 * it back; the lamps light for the binding each gesture would press. */
static void test_lab_trackpad(void)
{
    static LabRun run;   /* static: a LabRun is big for the stack */
    run_lab(&run, LAB_TRACKPAD, 1, 90);          /* the first phase: a swipe right */
    const LabTrackpad *s = &run.state.trackpad;
    CHECK(s->cam_x > 0.0f && s->cam_y == 0.0f && s->zoom == 40.0f && s->total[TRACKPAD_WHEEL_X] > 0.0f);
    CHECK(s->lamp[INPUT_MOUSE_WHEEL_RIGHT - INPUT_MOUSE_WHEEL_UP] > 0.9f && s->lamp[INPUT_MOUSE_WHEEL_UP - INPUT_MOUSE_WHEEL_UP] == 0.0f);
    run_lab(&run, LAB_TRACKPAD, 1, 180);         /* then down: the view goes down the map */
    CHECK(s->cam_y > 0.0f);
    run_lab(&run, LAB_TRACKPAD, 1, 270);         /* then a spread: closer */
    CHECK(s->zoom > 40.0f && s->total[TRACKPAD_PINCH] > 0.0f);
    CHECK(SDL_fabsf(s->zoom - 40.0f * SDL_expf(s->total[TRACKPAD_PINCH])) < 0.01f);   /* the logs add up */
    run_lab(&run, LAB_TRACKPAD, 1, 630);         /* and FIRE at tick 620: back to the start */
    CHECK(s->resets == 1 && run.events_seen == 1 && s->cam_x == 0.0f && s->zoom == 40.0f);
}

/* The BAKE TEXT lab's own checks: the baked array is the file on disk, byte
 * for byte (the build copies data/ beside the test, as beside the program),
 * its numbers are counted right, and FIRE scrolls and comes back to the top. */
static void test_lab_bake_text(void)
{
    static LabRun run;
    run_lab(&run, LAB_BAKE_TEXT, 1, LAB_TEST_TICKS);
    const LabBakeText *s = &run.state.bake_text;
    char path[1024];
    SDL_snprintf(path, sizeof path, "%sdata/bake_lab.txt", SDL_GetBasePath());
    size_t size = 0;
    char *file = SDL_LoadFile(path, &size);   /* owned here: SDL_free below */
    REQUIRE(file != NULL);
    CHECK(size == lab_bake_text_size && (size_t)s->size == size && SDL_memcmp(file, lab_bake_text, size) == 0);
    CHECK(lab_bake_text[size] == '\0');
    CHECK(s->checksum == lab_bake_text_checksum(file, size) && s->checksum != lab_bake_text_checksum("", 0));
    SDL_free(file);
    /* The awkward characters came through, and every line was found. */
    CHECK(SDL_strchr(lab_bake_text, '"') != NULL && SDL_strchr(lab_bake_text, '\\') != NULL);
    int newlines = 0;
    for (size_t i = 0; i < lab_bake_text_size; i++) newlines += lab_bake_text[i] == '\n';
    CHECK(s->lines == newlines && s->shown == s->lines && s->lines > 16);
    /* The bot taps FIRE every 120 ticks from tick 0: five pages, one ping each. */
    CHECK(s->pages == (LAB_TEST_TICKS + 119) / 120 && run.events_seen == s->pages);
    /* Pages of 8 over a window of 16 (taps at ticks 0, 120, 240...): line 8,
     * 16, the last top, the top again, 8. */
    const int last = s->lines - 16;
    CHECK(last > 16 && s->top == 8);
    static LabRun end;
    run_lab(&end, LAB_BAKE_TEXT, 1, 300);   /* three taps: at the end, the view glided there */
    CHECK(end.state.bake_text.top == last && SDL_fabsf(end.state.bake_text.scroll - (float)last) < 0.1f);
    run_lab(&run, LAB_BAKE_TEXT, 1, 361);   /* the fourth tap: back to the top */
    CHECK(run.state.bake_text.top == 0);
    /* Scrolled to the end, the frame still draws and fits. */
    const RendererStats stats = draw_lab(LAB_BAKE_TEXT, &end.state);
    CHECK(stats.vertices > 0 && stats.dropped == 0);
}

/* FOG 2D: the bot walks, flickers the lights (FIRE at ticks 100 and 400),
 * zooms out (ALT at tick 200) and turns the wheel; the frame, darkness and
 * all, fits the batch. While flickering a light is below full strength. */
static void test_lab_fog2d(void)
{
    static LabRun run;
    run_lab(&run, LAB_FOG2D, 3, 300);
    const LabFog2d *s = &run.state.fog2d;
    CHECK(s->flicker == 1 && s->toggles == 1);
    float least = 1.0f;
    for (int i = 0; i <= LAB_FOG2D_LAMPS; i++) least = SDL_min(least, s->strength[i]);
    CHECK(least < 0.99f);
    run_lab(&run, LAB_FOG2D, 3, LAB_TEST_TICKS);
    CHECK(s->flicker == 0 && s->toggles == 2 && run.events_seen == 3);   /* two flickers and a zoom, a ping each */
    CHECK(s->zoom_target < 1.0f && s->camera.zoom < 1.0f);
    CHECK(s->sight != 460.0f && s->sight >= 160.0f && s->sight <= 1200.0f);
    CHECK(vec2_length(vec2_sub(s->pos, vec2(1600.0f, 950.0f))) > 100.0f);   /* it walked from the middle */
    const RendererStats st = draw_lab(LAB_FOG2D, &run.state);
    CHECK(st.dropped == 0 && st.vertices > 1000);
}

/* SPHERES: the bot zooms all the way in (the giant drawn close by, in 3D)
 * and out again; every frame on the way fits the batch. */
static void test_lab_sphere3d(void)
{
    static LabRun run;
    run_lab(&run, LAB_SPHERE3D, 1, 220);
    const LabSphere3d *s = &run.state.sphere3d;
    CHECK(s->dist < 3.3f && s->pitch != 0.3f);   /* at the giant's surface, tilted by the arrows */
    RendererStats st = draw_lab(LAB_SPHERE3D, &run.state);
    CHECK(st.vertices > 1000 && st.dropped == 0);
    run_lab(&run, LAB_SPHERE3D, 1, LAB_TEST_TICKS);
    CHECK(s->dist > 10.0f && s->moves == (LAB_TEST_TICKS + 149) / 150 && run.events_seen == s->moves);
    st = draw_lab(LAB_SPHERE3D, &run.state);
    CHECK(st.vertices > 1000 && st.dropped == 0);
}

/* RIG 3D: the bot steps through every rig (a blend each time), the camera
 * stays a camera (an orthonormal basis, a finite eye) and the seam picks
 * pillars under the swept pointer. */
static void test_lab_rig3d(void)
{
    static LabRun run;
    run_lab(&run, LAB_RIG3D, 1, LAB_TEST_TICKS);
    const LabRig3d *s = &run.state.rig3d;
    CHECK(s->switches == (LAB_TEST_TICKS + 49) / 150 && s->switches >= RIG3_KINDS - 1);
    CHECK(s->rig.kind == (Rig3Kind)((RIG3_THIRD + s->switches) % RIG3_KINDS));
    CHECK(s->hovers > 0 && s->hover >= -1 && s->hover < 8);
    const Basis3 b = rig3_basis_at(&s->rig, 0.5f);
    const DVec3 eye = rig3_eye_at(&s->rig, 0.5f);
    CHECK(SDL_fabsf(vec3_length(b.forward) - 1.0f) < 1e-4f && SDL_fabsf(vec3_dot(b.forward, b.up)) < 1e-4f);
    CHECK(dvec3_length(eye) < 200.0);
}

/* The ORTHO PICK lab's own checks: the bot switches the projection and
 * selects pillars; the pointer at the view's middle meets the ground at the
 * point looked at, in both projections. */
static void test_lab_ortho_pick(void)
{
    static LabRun run;
    run_lab(&run, LAB_ORTHO_PICK, 1, LAB_TEST_TICKS);
    const LabOrthoPick *s = &run.state.ortho_pick;
    CHECK(s->toggles == LAB_TEST_TICKS / 240 && s->selections > 0);   /* ALT every 240 ticks, from tick 120 */
    CHECK(s->pitch >= 0.25f && s->pitch <= 1.5f && s->zoom >= 3.0f && s->zoom <= 20.0f);
    for (int ortho = 0; ortho < 2; ortho++) {
        LabOrthoPick p;
        SDL_memset(&p, 0, sizeof p);
        lab_ortho_pick_start(&p, 1);
        Input in;
        SDL_memset(&in, 0, sizeof in);
        in.down[ACTION_ALT] = ortho == 1;
        lab_input_end(&in);
        EventQueue events;
        events_clear(&events);
        Rng rng;
        rng_seed(&rng, 1, 7u);
        const LabTick tick = { .in = &in, .dt = GAME_TICK_DT, .time = 0.0f, .events = &events, .rng = &rng };
        lab_ortho_pick_update(&p, &tick);   /* the pointer starts at the view's middle */
        CHECK(p.ortho == (ortho == 1) && p.on_ground);
        CHECK(SDL_fabsf(p.ground.x) < 0.01f && SDL_fabsf(p.ground.y) < 0.01f && SDL_fabsf(p.ground.z) < 0.01f);
    }
}

/* The TILE MAP MINIMAP lab: the bot walks the maze, the map fills in, FIRE switches it. */
static void test_lab_tilemap_minimap(void)
{
    static LabRun run;
    run_lab(&run, LAB_TILEMAP_MINIMAP, 3, LAB_TEST_TICKS * 3);
    const LabTilemapMinimap *s = &run.state.tilemap_minimap;
    const int seen_at_start = 20;   /* about what he sees from the first room, at most a sight's circle */
    CHECK(s->room_count >= 2 && s->floor_count > 0);
    CHECK(s->known_floor > seen_at_start * 4 && s->known_floor <= s->floor_count);
    CHECK(s->switches == LAB_TEST_TICKS * 3 / 360 && run.events_seen == s->switches);   /* one ping a switch */
    CHECK(!tilemap_box_blocked(&s->map, s->pos, 15.0f));   /* never inside a wall */
}

/* The ROUTES lab's own checks: the bot takes the player through the
 * traffic, movers are handed to near and back, never more than the budget
 * at once, the snap onto a route at a handback stays small, and the
 * one-way movers start again at their route's beginning. */
static void test_lab_routes(void)
{
    static LabRun run;
    run_lab(&run, LAB_ROUTES, 1, LAB_TEST_TICKS * 6);
    const LabRoutes *s = &run.state.routes;
    CHECK(s->to_near >= 10 && s->to_far >= 5 && s->to_near - s->to_far == s->lod.near_count);
    CHECK(s->most_near > 0 && s->most_near <= s->lod.budget);
    CHECK(s->max_snap < 15.0f);   /* the steering keeps a flown mover close to its line */
    CHECK(s->restarts > 0);
    int near = 0;
    for (int i = 0; i < LAB_ROUTES_MOVERS; i++) near += s->movers[i].near;
    CHECK(near == s->lod.near_count);
}

/* SPEED FX: the bot opens the throttle (the view widens), jumps once in ten
 * seconds (a ping as the spool starts, a boom on arrival), and every phase
 * of the jump draws within the batch. */
static void test_lab_speedfx(void)
{
    static LabRun run;
    run_lab(&run, LAB_SPEEDFX, 1, 240);   /* W held for 200 ticks: near the top speed */
    const LabSpeedfx *s = &run.state.speedfx;
    CHECK(s->throttle == 1.0f && s->speed > 300.0f && s->fov.fov > 1.15f + 0.3f && s->jumps == 0);
    run_lab(&run, LAB_SPEEDFX, 1, 300);   /* spooling */
    CHECK(s->phase == 1 && draw_lab(LAB_SPEEDFX, &run.state).dropped == 0);
    run_lab(&run, LAB_SPEEDFX, 1, 420);   /* in the tunnel */
    CHECK(s->phase == 2 && draw_lab(LAB_SPEEDFX, &run.state).dropped == 0);
    run_lab(&run, LAB_SPEEDFX, 1, LAB_TEST_TICKS);
    CHECK(s->jumps == 1 && run.events_seen == 2 && s->throttle < 1.0f);
}

/* The FAR BODIES lab: the bot turns the fixes every three seconds (a ping
 * each) and flies the whole path in, then a little way out. */
static void test_lab_far_bodies(void)
{
    static LabRun run;
    run_lab(&run, LAB_FAR_BODIES, 1, LAB_TEST_TICKS);
    const LabFarBodies *s = &run.state.far_bodies;
    CHECK(s->toggles == (LAB_TEST_TICKS + 179) / 180 && run.events_seen == s->toggles);
    CHECK(s->fixes == (s->toggles % 2 == 0 ? 1 : 0));
    CHECK(s->path > 0.8f && s->path < 1.0f);
}

/* How many times a drawn waveform jumps up: a column louder than the
 * quieter of the two before it by a quarter of the loudest column (a strike
 * may be heard over the last one's tail, and take two columns to rise). */
static int column_strikes(const float *peaks)
{
    float loudest = 0.0f;
    for (int c = 0; c < LAB_SYNTH_COLUMNS; c++) loudest = SDL_max(loudest, peaks[c]);
    int strikes = 0;
    bool rising = false;   /* counted already: a strike over two columns counts once */
    for (int c = 0; c < LAB_SYNTH_COLUMNS; c++) {
        const float a = c > 0 ? peaks[c - 1] : 0.0f, b = c > 1 ? peaks[c - 2] : 0.0f;
        const bool jump = peaks[c] - SDL_min(a, b) > 0.25f * loudest;
        if (jump && !rising) strikes++;
        rising = jump;
    }
    return strikes;
}

/* The SYNTH lab: its waveforms show each strike (two for the ding-dong, three
 * for the bell, one for each sound before), its bot plays every example and
 * its before, and an EVT_LAB_SOUND plays the sound its value names. */
static void test_lab_synth(void)
{
    static LabRun run;
    run_lab(&run, LAB_SYNTH, 1, LAB_TEST_TICKS);
    const LabSynth *s = &run.state.synth;
    CHECK(column_strikes(s->peaks[0][LAB_SYNTH_WITH]) == 2 && column_strikes(s->peaks[0][LAB_SYNTH_BEFORE]) == 1);
    CHECK(column_strikes(s->peaks[1][LAB_SYNTH_WITH]) == 3 && column_strikes(s->peaks[1][LAB_SYNTH_BEFORE]) == 1);
    CHECK(column_strikes(s->peaks[2][LAB_SYNTH_WITH]) == 2 && column_strikes(s->peaks[2][LAB_SYNTH_BEFORE]) == 1);
    CHECK(s->seconds[0][LAB_SYNTH_WITH] > 1.4f && s->seconds[2][LAB_SYNTH_WITH] > s->seconds[2][LAB_SYNTH_BEFORE]);
    /* Every 200 ticks the bot picks the next and plays it, then its before. */
    CHECK(s->plays == 2 * (LAB_TEST_TICKS / 200) && run.events_seen == s->plays);
    CHECK(s->pick == (LAB_TEST_TICKS / 200) % LAB_SYNTH_EXAMPLES);

    GameEvent e;
    SDL_zero(e);
    e.type = EVT_LAB_SOUND;
    e.value = (int)SFX_LAB_ECHO;
    SfxId id;
    float volume, pan;
    CHECK(sound_for_event(&e, &id, &volume, &pan) && id == SFX_LAB_ECHO && volume > 0.0f);
    e.type = EVT_LAB_PING;   /* the other labs' events keep their own sound */
    CHECK(sound_for_event(&e, &id, &volume, &pan) && id == SFX_POP);
}

/* Presses one action for a tick (and lets go of everything else). */
/* One tick of the STORY FRONT END lab with action 'a' held (ACTION_COUNT:
 * none) and the arrows' axis at 'look_y'. */
static void story_tick(LabStoryFrontend *s, Action a, float look_y)
{
    static Input in;
    static EventQueue events;
    static Rng rng;
    lab_input_begin(&in);
    if (a != ACTION_COUNT) in.down[a] = true;
    in.axis[AXIS_LOOK_Y] = look_y;
    lab_input_end(&in);
    events_clear(&events);
    const LabTick t = { .in = &in, .dt = GAME_TICK_DT, .events = &events, .rng = &rng };
    lab_story_frontend_update(s, &t);
    /* Let go, so the next press is a new one. */
    lab_input_begin(&in);
    lab_input_end(&in);
    lab_story_frontend_update(s, &t);
}

/* The STORY FRONT END lab: its rows follow the save, and a choice takes
 * the engine's route (ui/front_menu.h) with a story's flags. */
static void test_lab_story_frontend(void)
{
    static LabRun run;
    run_lab(&run, LAB_STORY_FRONTEND, 1, LAB_TEST_TICKS);
    CHECK(run.state.story_frontend.choices > 0);
    CHECK(run.state.story_frontend.has_save);   /* the bot put a save on the disk at tick 480 */

    static LabStoryFrontend s;
    SDL_memset(&s, 0, sizeof s);
    lab_story_frontend_start(&s, 1);
    CHECK(front_menu_find(&s.menu, FRONT_ACTION_GAME + 1) == -1);   /* no save: no CONTINUE */
    CHECK(s.cursor == 0 && strcmp(s.menu.items[0].words, "NEW GAME") == 0);
    story_tick(&s, ACTION_FIRE, 0.0f);
    CHECK(s.route == FRONT_ROUTE_PLAY && s.choices == 1);   /* NEW GAME: straight into play, no launch screen */
    story_tick(&s, ACTION_COUNT, 1.0f);   /* down to LOAD */
    story_tick(&s, ACTION_FIRE, 0.0f);
    CHECK(s.route == FRONT_ROUTE_NONE);   /* nothing to load yet */
    story_tick(&s, ACTION_ALT, 0.0f);     /* a save appears: CONTINUE on top */
    CHECK(s.has_save && strcmp(s.menu.items[0].words, "CONTINUE") == 0);
    story_tick(&s, ACTION_FIRE, 0.0f);    /* the marker stayed on row 1: now NEW GAME again */
    CHECK(s.route == FRONT_ROUTE_PLAY);
    for (int i = 0; i < s.menu.count; i++) {   /* down to SETTINGS: an engine screen */
        if (s.menu.items[s.cursor].action == FRONT_ACTION_SETTINGS) break;
        story_tick(&s, ACTION_COUNT, 1.0f);
    }
    story_tick(&s, ACTION_FIRE, 0.0f);
    CHECK(s.route == FRONT_ROUTE_SETTINGS);
}

static void press(World *w, Input *in, Action a)
{
    lab_input_begin(in);
    in->down[a] = true;
    lab_input_end(in);
    world_update(w, in, GAME_TICK_DT);
}

/* A tick with nothing held, and the menu's up / down at 'menu_y'. */
static void idle(World *w, Input *in, float menu_y)
{
    lab_input_begin(in);
    lab_input_end(in);
    in->menu_y = menu_y;
    world_update(w, in, GAME_TICK_DT);
}

/* NEXT LAB and PREVIOUS LAB move round the list, each lab starting afresh. */
static void test_world_switching(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_game(&w, 5, DIFFICULTY_NORMAL);
    CHECK(w.phase == PHASE_PLAYING && w.lab == (LabId)0 && !w.list_open);
    CHECK(saw_event(&w, EVT_GAME_STARTED, -1) && saw_event(&w, EVT_LAB_CHANGED, 0));
    for (int t = 0; t < 30; t++) idle(&w, &in, 0.0f);
    CHECK(w.lab_time > 0.4f);
    press(&w, &in, ACTION_NEXT_LAB);
    CHECK(w.lab == lab_step((LabId)0, 1) && w.lab_time == 0.0f && saw_event(&w, EVT_LAB_CHANGED, (int)w.lab));
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_PREV_LAB);
    CHECK(w.lab == (LabId)0);
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_PREV_LAB);
    CHECK(w.lab == (LabId)(LAB_COUNT - 1));   /* wraps round to the last */
    world_cheat_skip_wave(&w);
    CHECK(w.lab == (LabId)0);
}

/* The list: it opens on the open lab, a held key steps once, FIRE picks,
 * the pointer points; the lab waits while it is open. */
static void test_world_list(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_game(&w, 6, DIFFICULTY_NORMAL);
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_LAB_LIST);
    CHECK(w.list_open && w.list_cursor == (int)w.lab);
    const float waited = w.lab_time;
    for (int t = 0; t < 10; t++) idle(&w, &in, 1.0f);   /* down, held for ten ticks */
    CHECK(w.list_cursor == (int)lab_step(w.lab, 1) && w.lab_time == waited);
    idle(&w, &in, 0.0f);
    idle(&w, &in, -1.0f);
    CHECK(w.list_cursor == (int)w.lab);
    /* The pointer over the first row puts the cursor there. */
    lab_input_begin(&in);
    lab_input_end(&in);
    in.mouse_moved = in.mouse_seen = true;
    in.mouse_y = tune.list_top + tune.list_row_height * 0.5f;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.list_cursor == 0);
    in.mouse_moved = false;
    idle(&w, &in, 1.0f);
    const int picked = w.list_cursor;
    press(&w, &in, ACTION_FIRE);
    CHECK(!w.list_open && w.lab == (LabId)picked && saw_event(&w, EVT_LAB_CHANGED, picked));
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_LAB_LIST);
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_LAB_LIST);   /* L again shuts it */
    CHECK(!w.list_open);
}

/* A tick with the pointer over list row 'row', reported as moved. */
static void point_at_row(World *w, Input *in, int row)
{
    lab_input_begin(in);
    lab_input_end(in);
    in->mouse_moved = in->mouse_seen = true;
    in->mouse_y = tune.list_top + ((float)row + 0.5f) * tune.list_row_height;
    world_update(w, in, GAME_TICK_DT);
}

/* A list longer than it shows, scrolled to its end: the pointer over a
 * middle row picks that row's lab and stays on it, tick after tick, and
 * the list does not scroll under it. The keys and the wheel scroll, just
 * far enough to keep the cursor in view. */
static void test_world_list_scrolled(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    enum { ROWS = 5, ROW = 2 };
    CHECK(LAB_COUNT > ROWS + 2);
    tune.list_rows = ROWS;
    start_game(&w, 6, DIFFICULTY_NORMAL);
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_PREV_LAB);   /* round to the last lab */
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_LAB_LIST);
    const int first = (int)LAB_COUNT - ROWS;
    CHECK(w.list_open && w.list_cursor == (int)LAB_COUNT - 1 && world_list_first_row(&w) == first);
    for (int t = 0; t < 8; t++) {
        point_at_row(&w, &in, ROW);
        CHECK(w.list_cursor == first + ROW && world_list_first_row(&w) == first);
    }
    in.mouse_moved = false;
    /* Up with the key, past the top row shown: the list scrolls a row at a time. */
    for (int k = 0; k < ROW + 1; k++) {
        idle(&w, &in, -1.0f);
        idle(&w, &in, 0.0f);
    }
    CHECK(w.list_cursor == first - 1 && world_list_first_row(&w) == first - 1);
    /* The wheel down: the cursor goes down inside what is shown, no scroll. */
    lab_input_begin(&in);
    lab_input_end(&in);
    in.wheel = -1.0f;
    world_update(&w, &in, GAME_TICK_DT);
    CHECK(w.list_cursor == first && world_list_first_row(&w) == first - 1);
    /* The pointer again, on the last row shown; a click opens exactly that lab. */
    point_at_row(&w, &in, ROWS - 1);
    point_at_row(&w, &in, ROWS - 1);
    const int picked = first - 1 + ROWS - 1;
    CHECK(w.list_cursor == picked && world_list_first_row(&w) == first - 1);
    press(&w, &in, ACTION_FIRE);
    CHECK(!w.list_open && w.lab == (LabId)picked);
    /* Opened again, the list is where it was left, the open lab's row in view. */
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_LAB_LIST);
    CHECK(w.list_open && w.list_cursor == picked && world_list_first_row(&w) == first - 1);
    tuning_reset(&tune);
}

/* Who gets "back" (the GAME_WANTS_BACK hook, states/play_back.h): BACK
 * shuts the list, which the World answers for while it is open; Esc still
 * pauses; with the list shut on a lab without a screen of its own, both
 * pause. play_takes_back is what states/play.c does with the answer. */
static void test_world_back(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_game(&w, 9, DIFFICULTY_NORMAL);
    idle(&w, &in, 0.0f);
    CHECK(w.lab == LAB_HELLO && world_wants_back(&w) == GAME_BACK_PAUSES);
    CHECK(play_takes_back(world_wants_back(&w), false, true));   /* Backspace pauses */
    press(&w, &in, ACTION_LAB_LIST);
    CHECK(w.list_open && world_wants_back(&w) == GAME_BACK_TO_WORLD);
    CHECK(!play_takes_back(world_wants_back(&w), false, true));  /* Backspace / pad B: to the World */
    CHECK(play_takes_back(world_wants_back(&w), true, true));    /* Esc: still the pause */
    const LabId lab = w.lab;
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_BACK);   /* the World receives BACK: the list shuts, the lab stays */
    CHECK(!w.list_open && w.lab == lab && world_wants_back(&w) == GAME_BACK_PAUSES);
}

/* The WANTS BACK lab: its answer follows its panel, BACK shuts it, MENU is
 * counted only once ALT lets it through; and the bot opens and shuts it. */
static void test_lab_wants_back(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_game(&w, 10, DIFFICULTY_NORMAL);
    world_open_lab(&w, LAB_WANTS_BACK);
    const LabWantsBack *s = &w.lab_state.wants_back;
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_BACK);   /* shut: in play this paused; the lab ignores it */
    CHECK(!s->panel_open && s->backs == 0 && world_wants_back(&w) == GAME_BACK_PAUSES);
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_FIRE);
    CHECK(s->panel_open && s->opens == 1 && world_wants_back(&w) == GAME_BACK_TO_WORLD);
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_MENU);   /* Start: in play it paused; not counted */
    CHECK(s->panel_open && s->menus == 0);
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_BACK);
    CHECK(!s->panel_open && s->backs == 1 && world_wants_back(&w) == GAME_BACK_PAUSES);
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_ALT);    /* Esc and Start through too */
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_FIRE);
    CHECK(s->menu_too && world_wants_back(&w) == GAME_BACK_AND_MENU_TO_WORLD);
    CHECK(!play_takes_back(world_wants_back(&w), true, true));   /* Esc reaches the lab */
    idle(&w, &in, 0.0f);
    press(&w, &in, ACTION_MENU);
    CHECK(s->panel_open && s->menus == 1);
    /* The bot: each round of five seconds opens and shuts the panel; ALT
     * switches at the end of the first round and of the third, so the
     * second sends MENU through (and the fourth does not). */
    static LabRun run;
    run_lab(&run, LAB_WANTS_BACK, 3, 600);
    const LabWantsBack *b = &run.state.wants_back;
    CHECK(b->opens == 2 && b->backs == 2 && !b->panel_open && b->menu_too && b->menus == 1);
    run_lab(&run, LAB_WANTS_BACK, 3, 1200);
    CHECK(b->opens == 4 && b->backs == 4 && b->menus == 2 && !b->menu_too);
}

/* The demo moves on after tune.demo_lab_seconds; a pinned lab stays. */
static void test_demo(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    const GameSetup setup = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 2027, .demo = true };
    const int ticks = (int)((tune.demo_lab_seconds + 1.0f) * (float)GAME_TICK_RATE);
    for (int pinned = 0; pinned < 2; pinned++) {
        world_start(&w, &setup);
        w.lab_pinned = pinned != 0;
        int changes = 0;
        for (int t = 0; t < ticks; t++) {
            demo_bot_input(&w, &in, (Uint64)t);
            world_update(&w, &in, GAME_TICK_DT);
            changes += saw_event(&w, EVT_LAB_CHANGED, -1);
            CHECK(w.events.dropped == 0);
        }
        if (pinned) CHECK(changes == 0 && w.lab_time > tune.demo_lab_seconds);
        else CHECK(changes == 1 && w.lab == lab_step((LabId)0, 1) && w.lab_time < 1.5f);
    }
}

/* One demo, as long as the engine lets it run (tune.demo_seconds,
 * states/demo.c), shows every lab: each demo starts at the first lab, so a
 * demo too short for the list would never reach the labs at its end. If
 * this fails after a lab was added: raise demo_seconds in data/tuning.cfg. */
static void test_demo_shows_every_lab(void)
{
    static World w;
    static bool shown[LAB_COUNT];   /* static: zeroed, and LAB_COUNT is an enum constant, so it is a plain array */
    Input in;
    SDL_memset(&in, 0, sizeof in);
    const GameSetup setup = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 2028, .demo = true };
    CHECK(tune.demo_seconds >= (float)LAB_COUNT * tune.demo_lab_seconds);
    world_start(&w, &setup);
    shown[w.lab] = true;
    for (int t = 0; t < (int)(tune.demo_seconds * (float)GAME_TICK_RATE); t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
        shown[w.lab] = true;
    }
    int count = 0;
    for (int i = 0; i < LAB_COUNT; i++) count += shown[i] ? 1 : 0;
    CHECK(count == (int)LAB_COUNT);
    if (count != (int)LAB_COUNT) fprintf(stderr, "  the demo showed %d labs of %d\n", count, (int)LAB_COUNT);
}

/* What one lab's bot did with the pointer is gone when the next tick's
 * controls begin: nothing of it reaches the lab the demo opens next. */
static void test_demo_pointer_is_cleared(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    const GameSetup setup = { .mode = MODE_CLASSIC, .difficulty = DIFFICULTY_NORMAL, .seed = 2029, .demo = true };
    world_start(&w, &setup);
    w.list_open = true;   /* here the bot only presses LAB LIST: it sets no pointer field itself */
    in.mouse_x = 700.0f;
    in.mouse_y = 300.0f;
    in.mouse_moved = in.mouse_seen = true;
    for (int b = 0; b < INPUT_MOUSE_BUTTONS; b++) in.mouse_down[b] = in.mouse_pressed[b] = true;
    demo_bot_input(&w, &in, 0);
    bool clear = in.mouse_x == 0.0f && in.mouse_y == 0.0f && !in.mouse_moved && !in.mouse_seen;
    for (int b = 0; b < INPUT_MOUSE_BUTTONS; b++) clear = clear && !in.mouse_down[b] && !in.mouse_pressed[b] && in.mouse_was_down[b];
    CHECK(clear);
    /* And from lab to lab: ORTHO PICK's bot points every tick; on the next
     * lab's first tick the pointer is only what that lab's own bot set. */
    world_open_lab(&w, LAB_ORTHO_PICK);
    for (int t = 0; t < 30; t++) {
        demo_bot_input(&w, &in, (Uint64)t);
        world_update(&w, &in, GAME_TICK_DT);
    }
    CHECK(in.mouse_seen && in.mouse_moved);
    world_open_lab(&w, LAB_HELLO);   /* HELLO's bot never touches the pointer */
    demo_bot_input(&w, &in, 31);
    CHECK(!in.mouse_seen && !in.mouse_moved && in.mouse_x == 0.0f && in.mouse_y == 0.0f);
}

/* A whole frame, with the list open and shut, fits the batch. */
static void test_world_draw(void)
{
    static World w;
    static Renderer r;
    static Vertex buffer[RENDERER_MAX_VERTICES];
    start_game(&w, 8, DIFFICULTY_NORMAL);
    for (int open = 0; open < 2; open++) {
        w.list_open = open != 0;
        renderer_begin_collect(&r, buffer, RENDERER_MAX_VERTICES);
        world_draw(&w, &r, NULL, 0, 0.5f);
        const RendererStats stats = renderer_stats(&r);
        CHECK(stats.vertices > 0 && stats.dropped == 0);
    }
}

/* The words the labs give the engine's screens are in the vector font. */
static void test_words(void)
{
    for (int p = 0; p < howto_page_count(); p++) {
        CHECK(drawable(howto_title(p)));
        for (int l = 0; l < howto_line_count(p); l++) CHECK(drawable(howto_name(p, l)) && drawable(howto_line(p, l)));
    }
    for (int m = 0; m < MODE_COUNT; m++) CHECK(drawable(game_mode_name((GameMode)m)) && drawable(game_mode_about((GameMode)m)));
    for (int s = 0; s < SHIP_COUNT; s++) CHECK(drawable(ship_def((ShipType)s)->name) && drawable(ship_def((ShipType)s)->about));
}

/* The POINTER STICK lab through the World: the pointer's place steers, ALT
 * asks the engine for mouse-look (GAME_MOUSE_LOOK_ON: labs_mouse_look),
 * the list and a lab opened afresh give the pointer back. */
static void test_lab_pointer_stick(void)
{
    static World w;
    Input in;
    SDL_memset(&in, 0, sizeof in);
    start_game(&w, 9, DIFFICULTY_NORMAL);
    world_open_lab(&w, LAB_POINTER_STICK);
    CHECK(!labs_mouse_look(&w));
    lab_input_begin(&in);
    lab_input_end(&in);
    in.mouse_seen = in.mouse_moved = true;
    in.mouse_x = (float)GAME_WIDTH * 0.5f + 1000.0f;   /* far right of the middle: a full right turn */
    in.mouse_y = (float)GAME_HEIGHT * 0.5f;
    world_update(&w, &in, GAME_TICK_DT);
    const LabPointerStick *s = &w.lab_state.pointer_stick;
    CHECK(SDL_fabsf(s->steer.x - 1.0f) < 0.001f && s->steer.y == 0.0f);
    press(&w, &in, ACTION_ALT);
    CHECK(s->mouse_look && labs_mouse_look(&w) && s->switches == 1);
    press(&w, &in, ACTION_LAB_LIST);
    CHECK(w.list_open && !labs_mouse_look(&w));   /* the list wants a free pointer */
    idle(&w, &in, 0.0f);                           /* let go, so the next press is a new one */
    press(&w, &in, ACTION_LAB_LIST);
    CHECK(!w.list_open && labs_mouse_look(&w));
    world_open_lab(&w, LAB_POINTER_STICK);
    CHECK(!labs_mouse_look(&w));   /* a lab opens with the pointer free */
    /* The bot's ten seconds pass through both modes. */
    static LabRun run;
    run_lab(&run, LAB_POINTER_STICK, 1, LAB_TEST_TICKS);
    CHECK(run.state.pointer_stick.switches >= 2 && run.state.pointer_stick.curve != 1);
}

int main(void)
{
    printf("test_labs\n");
    test_list_of_labs();
    test_every_lab();
    test_lab_hello();
    test_lab_theme_face();
    test_lab_poly2d();
    test_lab_dvec3();
    test_lab_kepler();
    test_lab_orbit3d();
    test_lab_eyeview();
    test_lab_trackpad();
    test_lab_bake_text();
    test_lab_fog2d();
    test_lab_sphere3d();
    test_lab_ortho_pick();
    test_lab_rig3d();
    test_lab_tilemap_minimap();
    test_lab_routes();
    test_lab_speedfx();
    test_lab_far_bodies();
    test_lab_synth();
    test_lab_launch_lines();
    test_lab_cockpit();
    test_lab_save_slots();
    test_lab_doors2d();
    test_lab_dialogue();
    test_lab_script();
    test_lab_story_frontend();
    test_lab_people2d();
    test_world_switching();
    test_world_list();
    test_world_list_scrolled();
    test_lab_pointer_stick();
    test_world_back();
    test_lab_wants_back();
    test_demo();
    test_demo_shows_every_lab();
    test_demo_pointer_is_cleared();
    test_world_draw();
    test_words();
    return test_finish();
}
