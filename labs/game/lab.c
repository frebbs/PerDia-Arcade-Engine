/* =============================================================================
 * game/lab.c: the labs' table and their calls, made from game/labs.def
 * (see lab.h)
 *
 * Every function here is a 'switch' whose cases the X-macro writes: for the
 * line LAB(HELLO, hello, LabHello, ...) the case is
 *     case LAB_HELLO: lab_hello_update(&s->hello, t); break;
 * ('##' glues words together while the macro is expanded). A lab added to
 * the list gets its cases without a change to this file. Then the leave
 * hook (lab_on_leave) and, at the end, the labs' sound hook: EVT_LAB_SOUND plays the sound its value names.
 * ============================================================================= */

#include "game/lab.h"

#include <SDL3/SDL.h>
#include "game/game_info.h"   /* labs_sound_for_event, the GAME_SOUND_FOR_EVENT hook defined at the end */

/* The table, in the list's order: [LAB_HELLO] = { "hello", ... }. 'static
 * const': built into the program, read-only. */
static const LabInfo LABS[LAB_COUNT] = {
#define LAB(ID, name, Type, title, line) [LAB_##ID] = { #name, title, line },
#include "game/labs.def"
#undef LAB
};

const LabInfo *lab_info(int index)
{
    return &LABS[(index >= 0 && index < LAB_COUNT) ? index : 0];
}

LabId lab_find(const char *name)
{
    for (int i = 0; name != NULL && i < LAB_COUNT; i++) {
        if (SDL_strcmp(LABS[i].name, name) == 0) return (LabId)i;
    }
    return LAB_COUNT;
}

LabId lab_step(LabId id, int step)
{
    const int n = (int)LAB_COUNT;
    return (LabId)((((int)id + step) % n + n) % n);   /* % can be negative in C: add n and take it again */
}

/* The open lab's leave function (lab_on_leave), or NULL. */
static LabLeave g_leave;

void lab_on_leave(LabLeave leave)
{
    g_leave = leave;
}

void lab_leave(void)
{
    const LabLeave leave = g_leave;
    g_leave = NULL;   /* forgotten first: called once even if it registers again */
    if (leave != NULL) leave();
}

void lab_start(LabId id, LabState *s, Uint64 seed)
{
    lab_leave();   /* the lab that was open (or this one, started again) lets go of what it made */
    SDL_memset(s, 0, sizeof *s);   /* the whole union, padding too: two starts give the same bytes */
    switch (id) {
#define LAB(ID, name, Type, title, line) case LAB_##ID: lab_##name##_start(&s->name, seed); break;
#include "game/labs.def"
#undef LAB
    default: break;
    }
}

void lab_update(LabId id, LabState *s, const LabTick *t)
{
    switch (id) {
#define LAB(ID, name, Type, title, line) case LAB_##ID: lab_##name##_update(&s->name, t); break;
#include "game/labs.def"
#undef LAB
    default: break;
    }
}

void lab_draw(LabId id, const LabState *s, Renderer *r, float alpha, float time)
{
    switch (id) {
#define LAB(ID, name, Type, title, line) case LAB_##ID: lab_##name##_draw(&s->name, r, alpha, time); break;
#include "game/labs.def"
#undef LAB
    default: break;
    }
}

void lab_bot(LabId id, const LabState *s, Input *in, Uint64 tick)
{
    switch (id) {
#define LAB(ID, name, Type, title, line) case LAB_##ID: lab_##name##_bot(&s->name, in, tick); break;
#include "game/labs.def"
#undef LAB
    default: break;
    }
}

void lab_input_begin(Input *in)
{
    for (int a = 0; a < ACTION_COUNT; a++) {
        in->was_down[a] = in->down[a];
        in->down[a] = false;
    }
    for (int k = 0; k < AXIS_COUNT; k++) in->axis[k] = 0.0f;
    in->mouse_dx = in->mouse_dy = 0.0f;
    in->wheel = in->wheel_x = in->pinch = 0.0f;
    in->menu_x = in->menu_y = 0.0f;
    /* The pointer too: no place, not seen, not moved, no button. A bot that
     * uses it sets it again every tick. Without this, what one lab's bot
     * left here (a click, "the pointer moved") would still be set when the
     * demo opens the next lab, whose bot may never touch the pointer. */
    in->mouse_x = in->mouse_y = 0.0f;
    in->mouse_moved = in->mouse_seen = false;
    for (int b = 0; b < INPUT_MOUSE_BUTTONS; b++) {
        in->mouse_was_down[b] = in->mouse_down[b];
        in->mouse_down[b] = false;
        in->mouse_pressed[b] = false;
    }
}

void lab_input_end(Input *in)
{
    for (int a = 0; a < ACTION_COUNT; a++) in->pressed[a] = in->down[a] && !in->was_down[a];
    in->move_x = in->axis[AXIS_MOVE_X];
    in->move_y = in->axis[AXIS_MOVE_Y];
}

void lab_emit(const LabTick *t, EventType type, int value, float x)
{
    /* A compound literal: every field not named is zero. The queue copies
     * it, so it may go when this returns. */
    const GameEvent e = { .type = type, .value = value, .x = x, .wave = 1, .lives = 1 };
    events_push(t->events, &e);
}

bool labs_sound_for_event(const GameEvent *e, SfxId *id, float *volume)
{
    (void)volume;   /* the table's loudness (game/sounds.def) stays */
    if (e->type == EVT_LAB_SOUND && e->value >= 0 && e->value < SFX_COUNT) {
        *id = (SfxId)e->value;   /* an int that names a sound: the lab emitted an SfxId */
    }
    return true;
}
