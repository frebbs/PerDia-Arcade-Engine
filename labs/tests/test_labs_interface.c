/* =============================================================================
 * tests/test_labs_interface.c: the checks of the interface's labs, run
 * headless
 *
 * The labs that show the interface (UI, UI SCREEN, TITLE LAYOUT, SCREEN
 * LAYOUT) have checks of their own beyond what test_labs.c's test_every_lab
 * does for every lab (played twice from one seed, drawn without overflow):
 * what the bot reached with its keys and pointer, and that the pointer
 * picks the menu row a table draws under it. They are here, apart, so that
 * neither file passes the size limit (tools/check_sizes.py).
 *
 * The big things are 'static': too big for the stack.
 * ============================================================================= */

#include "test_common.h"
#include "labs_test.h"   /* LabRun, run_lab, draw_lab */

#include <SDL3/SDL.h>
#include "core/tuning.h"
#include "render/layer.h"

/* UI SCREEN: in its first lap the bot, with the keys alone, opens the
 * screen, flips ORBITS, raises SPEED, takes a body away, turns to LOOK,
 * chooses the second look and steps the backdrop twice, shuts the screen
 * with BACK, and then clicks a pin. The four baked style files parse. */
static void test_lab_ui_screen(void)
{
    static LabRun run;
    run_lab(&run, LAB_UI_SCREEN, 1, LAB_TEST_TICKS);
    const LabUiScreen *s = &run.state.ui_screen;
    CHECK(s->opens == 1 && !ui_screen_is_open(&s->screen) && s->screen.shown == 0.0f && s->screen.page == 1);
    CHECK(!s->orbits && s->arrows && s->speed > 1.15f && s->bodies == LAB_UI_SCREEN_BODIES - 1);
    CHECK(s->style == 1 && s->style_set == 1 && s->backdrop == 2 && s->style_errors == 0);
    CHECK(s->picks == 1 && s->picked >= 0 && s->picked < s->bodies);
    run_lab(&run, LAB_UI_SCREEN, 1, LAB_TEST_TICKS * 2);   /* the second lap: HELP, the fourth look, a backdrop back */
    CHECK(s->opens == 2 && s->style == 3 && s->backdrop == 1 && s->style_errors == 0 && s->picks >= 1);
}

/* The UI lab: its bot's keys and pointer reach the acting pieces (the
 * engine's own checks of ui/ui.h are tests/test_ui.c). */
static void test_lab_ui(void)
{
    static LabRun run;
    run_lab(&run, LAB_UI, 5, LAB_TEST_TICKS);
    const LabUi *s = &run.state.ui;
    CHECK(s->set.pings > 0 && s->changes > s->set.pings);   /* the button, and other pieces too */
    CHECK(s->set.thrust != 0.5f && s->ui.focus != 0);   /* the slider moved; a piece has the focus */
    CHECK(s->ui.r == NULL && s->ui.acting_pieces == 8); /* no pointer kept between passes; every acting piece called */
    CHECK(ui_enabled(&s->ui) && ui_key_name(&s->keys, ACTION_ALT)[0] != '\0');   /* live again after two readouts; the prompts' keys were read */
    CHECK(run.events_seen >= s->set.pings);               /* each ping is an event (a sound) */
}

/* One tick of the TITLE LAYOUT lab: action 'a' held (ACTION_COUNT: none),
 * the pointer at 'at' on the real screen, moved there, 'click' pressing. */
static void title_layout_tick(LabTitleLayout *s, Action a, Vec2 at, bool click)
{
    static Input in;
    static EventQueue events;
    static Rng rng;
    lab_input_begin(&in);
    if (a != ACTION_COUNT) in.down[a] = true;
    lab_input_end(&in);
    in.mouse_seen = in.mouse_moved = true;
    in.mouse_x = at.x;
    in.mouse_y = at.y;
    in.mouse_pressed[INPUT_MOUSE_LEFT] = click;
    events_clear(&events);
    const LabTick t = { .in = &in, .dt = GAME_TICK_DT, .events = &events, .rng = &rng };
    lab_title_layout_update(s, &t);
}

/* The TITLE LAYOUT lab: the bot goes through the layouts and the words, and
 * in every layout the pointer picks the row the table draws under it. */
static void test_lab_title_layout(void)
{
    static LabRun run;
    run_lab(&run, LAB_TITLE_LAYOUT, 1, LAB_TEST_TICKS);
    CHECK(run.state.title_layout.steps >= LAB_TITLE_LAYOUTS && run.state.title_layout.style > 0);

    static LabTitleLayout s;
    SDL_memset(&s, 0, sizeof s);
    lab_title_layout_start(&s, 1);
    for (int k = 0; k < LAB_TITLE_LAYOUTS; k++) {
        CHECK(s.which == k);
        ScreenLayout l;
        lab_title_layout_build(&s, &l);
        CHECK((screen_layout_find(&l, SCREEN_PART_GAME, -1) >= 0) == (k > 0));   /* the default leaves no room for the game's part */
        /* Layouts 1 and 3 lie over a backdrop drawn in code: their BACKDROP part carries it, and it is drawn. */
        const ScreenPart *back = screen_layout_part(&l, SCREEN_PART_BACKDROP, -1);
        REQUIRE(back != NULL);
        CHECK((back->backdrop == SCREEN_BACKDROP_CODE) == (k == 1 || k == 3));
        CHECK((back->code.kind != UI_BACKDROP_NONE) == (k == 1 || k == 3));
        {
            static Renderer r;
            static Vertex buffer[RENDERER_MAX_VERTICES];
            renderer_begin_collect(&r, buffer, RENDERER_MAX_VERTICES);
            const ScreenContent sky = { .light = 1.0f, .time = 2.0f };
            screen_part_draw(&r, &l, screen_layout_find(&l, SCREEN_PART_BACKDROP, -1), &sky);
            CHECK((renderer_stats(&r).vertices > 0) == (k == 1 || k == 3));
        }
        title_layout_tick(&s, ACTION_COUNT, vec2(5.0f, 5.0f), false);            /* places the menu; the pointer far from it */
        const ScreenContent c = { .menu = &s.menu };
        const ScreenBox box = screen_layout_box(&l, screen_layout_find(&l, SCREEN_PART_MENU, -1), &c);
        for (int row = 0; row < s.menu.count; row++) {
            const Vec2 on = vec2(box.x + box.w * 0.5f, menu_row_y(&s.menu, box.y, row) + 12.0f);
            title_layout_tick(&s, ACTION_COUNT, lab_title_layout_to_screen(on), false);
            CHECK(s.menu.selected == row);
        }
        const int before = s.choices;
        title_layout_tick(&s, ACTION_COUNT, lab_title_layout_to_screen(vec2(box.x + box.w * 0.5f, menu_row_y(&s.menu, box.y, 1) + 12.0f)), true);
        CHECK(s.choices == before + 1 && s.chosen == 1);
        title_layout_tick(&s, ACTION_FIRE, vec2(5.0f, 5.0f), false);   /* the next layout: FIRE is the lab's, not the menu's */
        title_layout_tick(&s, ACTION_COUNT, vec2(5.0f, 5.0f), false);
        CHECK(s.choices == before + 1);
    }
    CHECK(s.which == 0 && s.steps == LAB_TITLE_LAYOUTS);
}

/* One tick of the SCREEN LAYOUT lab: action 'a' held (ACTION_COUNT: none),
 * the pointer at 'at' on the real screen, moved there, 'click' pressing. */
static void screen_layout_tick(LabScreenLayout *s, Action a, Vec2 at, bool click)
{
    static Input in;
    static EventQueue events;
    static Rng rng;
    lab_input_begin(&in);
    if (a != ACTION_COUNT) in.down[a] = true;
    lab_input_end(&in);
    in.mouse_seen = in.mouse_moved = true;
    in.mouse_x = at.x;
    in.mouse_y = at.y;
    in.mouse_pressed[INPUT_MOUSE_LEFT] = click;
    events_clear(&events);
    const LabTick t = { .in = &in, .dt = GAME_TICK_DT, .events = &events, .rng = &rng };
    lab_screen_layout_update(s, &t);
}

/* The SCREEN LAYOUT lab: the bot goes through the screens and both tables;
 * in each, every part with a box lies in the picture, the screen draws,
 * and the pointer picks the row the table draws under it. */
static void test_lab_screen_layout(void)
{
    static LabRun run;
    run_lab(&run, LAB_SCREEN_LAYOUT, 1, LAB_TEST_TICKS);
    CHECK(run.state.screen_layout.steps >= LAB_SCREEN_LAYOUT_SCREENS && run.events_seen > 0);

    static LabScreenLayout s;
    static Renderer r;
    static Vertex buffer[RENDERER_MAX_VERTICES];
    SDL_memset(&s, 0, sizeof s);
    lab_screen_layout_start(&s, 1);
    for (int k = 0; k < LAB_SCREEN_LAYOUT_SCREENS * 2; k++) {
        CHECK(s.which == k / 2 && s.restyled == k % 2 && s.menu.count == lab_screen_layout_rows(s.which));
        ScreenLayout l, made;
        lab_screen_layout_build(&s, &l);
        const LabScreenLayout plain = { .which = s.which };
        lab_screen_layout_build(&plain, &made);
        CHECK(same_bytes(&l, &made, sizeof l) == (s.restyled == 0));   /* ALT changes the table, and only ALT */
        for (int i = 0; i < l.count; i++) {
            const ScreenPart *p = &l.parts[i];
            if (p->kind != SCREEN_PART_VEIL && p->kind != SCREEN_PART_PANEL && (int)p->kind < (int)SCREEN_PART_OWN) continue;
            const ScreenBox box = screen_part_box(p);
            CHECK(box.w > 0.0f && box.h > 0.0f && box.x >= 0.0f && box.y >= 0.0f && box.x + box.w <= (float)GAME_WIDTH && box.y + box.h <= (float)GAME_HEIGHT);
        }
        renderer_begin_collect(&r, buffer, RENDERER_MAX_VERTICES);
        lab_screen_layout_draw(&s, &r, 0.5f, 2.0f);
        CHECK(renderer_stats(&r).vertices > 500 && renderer_stats(&r).dropped == 0);
        /* The lab's own tables put some parts after the bloom or over a code backdrop: more than words are drawn. */
        if (s.which == 1) CHECK((renderer_layer_vertices(&r, RENDER_LAYER_UI) > 0) == (s.restyled != 0));

        screen_layout_tick(&s, ACTION_COUNT, vec2(5.0f, 5.0f), false);   /* places the menu; the pointer far from it */
        if (s.menu.count > 0) {
            const ScreenContent c = { .menu = &s.menu };
            const ScreenBox box = screen_layout_box(&l, screen_layout_find(&l, SCREEN_PART_MENU, -1), &c);
            const float half = (s.menu.text_size > 0.0f ? s.menu.text_size : tune.menu_text_size) * 0.5f;
            for (int row = 0; row < s.menu.count; row++) {
                const Vec2 on = vec2(box.x + box.w * 0.5f, menu_row_y(&s.menu, box.y, row) + half);
                screen_layout_tick(&s, ACTION_COUNT, lab_screen_layout_to_screen(on), false);
                CHECK(s.menu.selected == row);
            }
            const int before = s.choices;
            screen_layout_tick(&s, ACTION_COUNT, lab_screen_layout_to_screen(vec2(box.x + box.w * 0.5f, menu_row_y(&s.menu, box.y, 1) + half)), true);
            CHECK(s.choices == before + 1 && s.chosen == 1);
        }
        /* On: ALT to the lab's own table, then ALT back and FIRE to the next screen. */
        screen_layout_tick(&s, ACTION_ALT, vec2(5.0f, 5.0f), false);
        screen_layout_tick(&s, ACTION_COUNT, vec2(5.0f, 5.0f), false);
        if (k % 2 == 1) {
            screen_layout_tick(&s, ACTION_FIRE, vec2(5.0f, 5.0f), false);
            screen_layout_tick(&s, ACTION_COUNT, vec2(5.0f, 5.0f), false);
        }
    }
    CHECK(s.which == 0 && s.restyled == 0 && s.steps == LAB_SCREEN_LAYOUT_SCREENS);
}

int main(void)
{
    printf("test_labs_interface\n");
    test_lab_ui();
    test_lab_ui_screen();
    test_lab_title_layout();
    test_lab_screen_layout();
    return test_finish();
}
