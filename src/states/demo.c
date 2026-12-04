/* =============================================================================
 * states/demo.c: attract mode
 *
 * When the title screen has sat untouched for a while, the game plays
 * itself: the scripted player (game/demo_bot.c) runs a real game in
 * app->world. Any key, button or stick movement goes straight back to the
 * title, and so does the end of the demo (tune.demo_seconds, or the bot's
 * game over).
 *
 * Nothing a demo does counts: the World is started with 'demo' set, so no
 * hi-score is kept and its events are marked cheated, which the
 * achievements and stats already ignore. The sounds still play.
 * ============================================================================= */

#include "states/state.h"
#include "ui/theme.h"   /* the colours by role (engine 0.28) */

#include "core/app.h"
#include "core/config.h"
#include "render/font.h"
#include "render/neon.h"   /* color_with_alpha */
#include "core/tuning.h"
#include "ui/screen_layout.h"   /* screen_text: words in the theme's face and layer */

#define DEMO_COLOR (ui_theme()->heading)
#define HINT_COLOR color_with_alpha(ui_theme()->subtitle, 0.85f)

static void demo_enter(App *app)
{
    app_play_music(app, app_music_for_world(&app->world));   /* the track this game would play */
    /* The bot's Input carries the PLAYER'S bindings (the bot presses actions,
     * not keys, so they change nothing it does): a HUD that names the keys
     * of its actions shows the real ones while the demo plays. */
    input_copy_bindings(&app->screens.demo.input, &app->input);
}

/* True if the player touched anything: an action, a stick, or ANY key or
 * button (even ones bound to nothing), the "press any key" promise. */
static bool player_woke_up(App *app)
{
    bool key    = input_take_key(&app->input) != SDL_SCANCODE_UNKNOWN;
    bool button = input_take_button(&app->input) != INPUT_PAD_NONE;
    return input_any_activity(&app->input) || key || button;
}

static void demo_update(App *app, float dt)
{
    World *w = &app->world;
    DemoScreen *d = &app->screens.demo;
    d->time += dt;
    bool over = w->phase == PHASE_GAME_OVER && w->phase_time > tune.demo_game_over;
    if (player_woke_up(app) || over || d->time > tune.demo_seconds) {
        state_reset(app, STATE_TITLE);
        return;
    }
    /* The bot's clock is the DEMO's own tick count (1 on its first tick),
     * not the program's uptime: a bot steers by it, and the same seed must
     * give the same game whenever the demo starts. */
    d->ticks++;
    demo_bot_input(w, &d->input, d->ticks);
    if (w->phase == PHASE_GAME_OVER) {   /* the demo doesn't play again: no game action is pressed there */
        for (int a = 0; a < ACTION_GAME_COUNT; a++) d->input.pressed[a] = false;
    }
    world_update(w, &d->input, dt);
    app_play_music(app, app_music_for_world(w));   /* (cheap when that track already plays) */
    app_dispatch_events(app);
    audio_set_music_intensity(&app->audio, world_music_intensity(w));
}

static void demo_draw(App *app, float alpha)
{
    Renderer *r = &app->renderer;
    world_draw(&app->world, r, &app->art, app->ui_ticks, alpha);
#ifdef PERDIA_DEV_SCENES
    if (SDL_getenv("PERDIA_NO_DEMO_LABEL") != NULL) return;   /* dev: footage for the README shows no label */
#endif

    /* "DEMO" and the way out, high on the screen (tune.demo_label_y), so
     * the text hides nothing of the play at the bottom.
     * The hint pulses gently: no hard blink, so it's fine with Reduce
     * Flashing too. */
    const float cx = (float)GAME_WIDTH * 0.5f, mid = tune.demo_label_y;
    const float demo_size = tune.demo_label_size, hint_size = tune.demo_hint_size, gap = tune.demo_gap;
    float demo_w = screen_text_width("DEMO", demo_size), hint_w = screen_text_width("PRESS ANY KEY", hint_size);
    float left = cx - (demo_w + gap + hint_w) * 0.5f;   /* both words centred as one line */
    /* screen_text places text by its TOP edge: half the size above the middle. */
    screen_text(r, "DEMO", vec2(left, mid - demo_size * 0.5f), demo_size, FONT_ALIGN_LEFT, color_with_alpha(DEMO_COLOR, 0.9f));
    float pulse = 0.55f + 0.45f * SDL_sinf(app->ui_time * 3.0f);
    screen_text(r, "PRESS ANY KEY", vec2(left + demo_w + gap, mid - hint_size * 0.5f), hint_size, FONT_ALIGN_LEFT,
                   color_with_alpha(HINT_COLOR, HINT_COLOR.a * pulse));
}

const StateDef STATE_DEF_DEMO = {
    .name    = "demo",
    .overlay = false,
    .enter   = demo_enter,
    .update  = demo_update,
    .draw    = demo_draw,
};
