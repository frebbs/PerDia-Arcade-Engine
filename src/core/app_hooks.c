/* =============================================================================
 * core/app_hooks.c: the App's services that hand a question on to the game
 *
 * Each function here asks one of the game's optional hooks (named in
 * game/game_info.h) and has the engine's own answer when the game names
 * none: today's day for the Daily run (GAME_DAILY_LOCAL_DAY), the music a
 * World wants (GAME_MUSIC_WANTED), the one call at start-up
 * (GAME_STARTED_UP), whether the pointer is captured for mouse-look
 * (GAME_MOUSE_LOOK, GAME_MOUSE_LOOK_ON) and who gets "back" in play
 * (GAME_WANTS_BACK). Declared in core/app.h; split from app.c, which holds
 * the window, the loop and the screens' services.
 * ============================================================================= */

#include "core/app.h"

#include "core/game_mode.h"   /* game_mode_daily_date / _local */
#include "game/game_info.h"   /* the hooks, if the game names them */
#include "systems/kvfile.h"   /* kv_pref_path: the save folder */
#include "systems/scores.h"   /* scores_date */

int app_today(void)
{
    /* The clock now, turned into the Daily's day by the game's choice of
     * UTC (the default) or the player's own date (core/game_mode.h). */
    SDL_Time now;
    if (!SDL_GetCurrentTime(&now)) {
        SDL_Log("Daily: can't read the clock (%s)", SDL_GetError());
        return scores_date(2026, 1, 1);
    }
    return game_mode_daily_date(now, game_mode_daily_local());
}

void app_started_up(bool unattended)
{
#ifdef GAME_STARTED_UP
    /* The game's one look at its save folder before the engine reads it
     * (game/game_info.h): files to bring over from an older version. An
     * unattended run writes no player files, so it hands NULL. */
    char folder[1024];
    const bool have = !unattended && kv_pref_path("", folder, sizeof folder);
    GAME_STARTED_UP(have ? folder : NULL);
#else
    (void)unattended;   /* (no hook: nothing to do) */
#endif
}

MusicId app_music_for_world(const World *w)
{
#ifdef GAME_MUSIC_WANTED
    MusicId want[5];
    return GAME_MUSIC_WANTED(w, want) > 0 ? want[0] : MUSIC_MENU;   /* the first one the game lists is the one to play */
#else
    (void)w;             /* a game with no list of its own has one track for play, whatever happens in it */
    return MUSIC_GAME;
#endif
}

int app_music_wanted(const World *w, MusicId want[5])
{
#ifdef GAME_MUSIC_WANTED
    /* The game's own choice (optional: named in game/game_info.h): it fills
     * 'want' with up to 5 tracks, the one to play first, then the ones to
     * have ready, and returns how many. */
    return GAME_MUSIC_WANTED(w, want);
#else
    want[0] = app_music_for_world(w);
    return 1;
#endif
}

bool app_mouse_look_wanted(bool unattended, StateId top, bool game_wants)
{
    return game_wants && !unattended && top == STATE_PLAY;
}

/* Whether the game wants mouse-look this tick. A game that names a
 * GAME_MOUSE_LOOK_ON hook in game/game_info.h is ASKED (its const World:
 * it may switch while it runs, a menu choice or a key of its own); one that
 * defines GAME_MOUSE_LOOK always wants it; any other never does. */
static bool game_wants_mouse_look(const App *app)
{
#ifdef GAME_MOUSE_LOOK_ON
    return GAME_MOUSE_LOOK_ON(&app->world);
#elif defined(GAME_MOUSE_LOOK)
    (void)app;
    return true;
#else
    (void)app;
    return false;
#endif
}

void app_update_mouse_look(App *app)
{
    const bool want = app_mouse_look_wanted(app->unattended, state_top(&app->states), game_wants_mouse_look(app));
    if (want != app->mouse_captured && app->window != NULL) {
        SDL_SetWindowRelativeMouseMode(app->window, want);
        app->mouse_captured = want;
    }
}

GameBack app_wants_back(const World *w)
{
#ifdef GAME_WANTS_BACK
    /* The game's own answer (optional: named in game/game_info.h): a screen
     * it draws inside play takes BACK (and maybe MENU) while it is open. */
    return GAME_WANTS_BACK(w);
#else
    (void)w;   /* no hook: the play screen pauses on both, as it always has */
    return GAME_BACK_PAUSES;
#endif
}
