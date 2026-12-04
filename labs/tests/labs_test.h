/* =============================================================================
 * tests/labs_test.h: what the labs' test files share
 *
 * A LabRun is one lab played on its own, as the World would play it:
 * run_lab starts it from a seed and plays it with its bot, draw_lab draws
 * it into a collecting renderer (render/renderer.h: no window, no GPU).
 * The functions are 'static' in a header: each test file that includes it
 * gets its own copy (a test is one .c file and this), and 'inline' keeps
 * the compiler quiet about a file that uses only some of them.
 *
 * The big things (a LabRun holds a whole LabState) are the caller's
 * 'static' variables: too big for the stack.
 * ============================================================================= */
#pragma once

#include <SDL3/SDL.h>
#include "test_common.h"

enum { LAB_TEST_TICKS = GAME_TICK_RATE * 10 };   /* ten seconds of play */

/* One lab played on its own, as the World would play it. */
typedef struct LabRun {
    LabState   state;
    Rng        rng;
    EventQueue events;
    Input      in;
    int        events_seen;    /* all the ticks' events, added up */
    int        events_dropped; /* events the queue had no room for: should stay 0 */
} LabRun;

/* Starts lab 'id' in 'run' from 'seed' and plays 'ticks' ticks with its bot. */
static inline void run_lab(LabRun *run, LabId id, Uint64 seed, int ticks)
{
    SDL_memset(run, 0, sizeof *run);   /* 'sizeof *run': the size of the LabRun, not of the pointer */
    rng_seed(&run->rng, seed, 7u);
    lab_start(id, &run->state, seed);
    float time = 0.0f;
    for (int t = 0; t < ticks; t++) {
        lab_input_begin(&run->in);
        lab_bot(id, &run->state, &run->in, (Uint64)t);
        lab_input_end(&run->in);
        events_clear(&run->events);
        const LabTick tick = { .in = &run->in, .dt = GAME_TICK_DT, .time = time, .events = &run->events, .rng = &run->rng };
        lab_update(id, &run->state, &tick);
        run->events_seen += run->events.count;
        run->events_dropped += run->events.dropped;
        time += GAME_TICK_DT;
    }
}

/* Draws lab 'id' into a collecting renderer; returns its counts. */
static inline RendererStats draw_lab(LabId id, const LabState *s)
{
    static Renderer r;
    static Vertex buffer[RENDERER_MAX_VERTICES];
    renderer_begin_collect(&r, buffer, RENDERER_MAX_VERTICES);
    lab_draw(id, s, &r, 0.5f, 3.0f);
    return renderer_stats(&r);
}
