/* =============================================================================
 * game/lab_save_slots.c: the SAVE SLOTS lab (see lab_save_slots.h)
 *
 * The rules (start / update) keep a tiny world and three slots of TEXT.
 * Saving fills a SlotData from the world (slot_data_set by name) and
 * encodes it into the slot's buffer; the card's summary is then made by
 * decoding that text again, so every card shows what a load would really
 * find. Loading decodes the text and copies the values back by name; a
 * damaged text is refused whole and the world is left as it was. Nothing
 * touches a file (a lab is pure; save_slots_* add the files in a game).
 * ============================================================================= */

#include "game/lab_save_slots.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"   /* GAME_WIDTH */
#include "core/math.h"
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: screen units and seconds. */
static const int   LAB_GAME_VERSION = 1;   /* this "game's" version of what its names mean */
static const int   DOOR_COINS   = 3;       /* coins that open the door */
static const float FLASH_TIME   = 0.6f;    /* seconds a card's flash lasts */
static const float PRESS_AT     = 0.5f;    /* how far an arrow or key must go to count as a press */
static const float WORLD_X      = 330.0f;  /* the world panel's middle */
static const float WORLD_Y      = 540.0f;
static const float WORLD_W      = 480.0f;
static const float WORLD_H      = 640.0f;
static const float CARD_X0      = 845.0f;  /* the first card's middle; the others follow at CARD_STEP */
static const float CARD_STEP    = 400.0f;
static const float CARD_Y       = 540.0f;
static const float CARD_W       = 370.0f;
static const float CARD_H       = 640.0f;
static const float BUTTON_Y     = 805.0f;  /* the buttons' middle, and their size and spacing */
static const float BUTTON_W     = 104.0f;
static const float BUTTON_H     = 46.0f;
static const float BUTTON_STEP  = 116.0f;
static const float LINE_WIDTH   = 3.0f;
static const float TEXT_SIZE    = 18.0f;
static const float HELP_Y       = 915.0f;
static const float HELP_SIZE    = 18.0f;

/* Colours: art direction, so they stay in code. */
static const Color FRAME   = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color PICKED  = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color GOOD    = { 0.45f, 1.0f, 0.45f, 1.0f };
static const Color BAD     = { 1.0f, 0.3f, 0.35f, 1.0f };
static const Color TEXT    = { 0.8f, 0.9f, 1.0f, 1.0f };
static const Color HELP    = { 0.55f, 0.7f, 0.85f, 1.0f };
static const Color LAMP_ON = { 1.0f, 0.8f, 0.35f, 1.0f };

/* The three buttons on each card, in order. */
enum { BUTTON_SAVE, BUTTON_LOAD, BUTTON_CLEAR, BUTTON_COUNT };
static const char *const BUTTON_WORDS[BUTTON_COUNT] = { "SAVE", "LOAD", "CLEAR" };

/* The flash kinds (LabSaveSlots.flash_kind). */
enum { FLASH_SAVE, FLASH_LOAD, FLASH_BAD, FLASH_CLEAR };

static float card_x(int slot) { return CARD_X0 + CARD_STEP * (float)slot; }

static Vec2 button_at(int slot, int button)
{
    return vec2(card_x(slot) + BUTTON_STEP * (float)(button - 1), BUTTON_Y);
}

/* ---- The rules ----------------------------------------------------------- */

void lab_save_slots_start(LabSaveSlots *s, Uint64 seed)
{
    (void)seed;   /* nothing random here */
    for (int i = 0; i < LAB_SLOT_COUNT; i++) slot_summary_make(&s->summary[i], SLOT_EMPTY, NULL);
    s->flash_slot = -1;
}

static void flash(LabSaveSlots *s, int slot, int kind)
{
    s->flash_slot = slot;
    s->flash_kind = kind;
    s->flash = 1.0f;
}

/* Re-reads slot 'slot's text into its card's summary, as a game's
 * save_slots_scan reads its files. */
static void note_slot(LabSaveSlots *s, int slot)
{
    if (s->text_len[slot] == 0) {
        slot_summary_make(&s->summary[slot], SLOT_EMPTY, NULL);
        return;
    }
    SlotData d;
    slot_data_clear(&d, 0);
    const SlotStatus st = slot_decode(&d, s->text[slot], LAB_GAME_VERSION);
    slot_summary_make(&s->summary[slot], st, &d);
}

static void save_slot(LabSaveSlots *s, const LabTick *t, int slot)
{
    SlotData d;
    slot_data_clear(&d, LAB_GAME_VERSION);
    slot_data_set(&d, "lamp", s->lamp ? 1 : 0);
    slot_data_set(&d, "coins", s->coins);
    slot_data_set(&d, "door", s->door);
    slot_data_set_text(d.label, sizeof d.label, s->lamp ? "LAMP LIT" : "IN THE DARK");
    (void)slot_data_set_id(d.scene, sizeof d.scene, s->door ? "hall" : "cellar");
    (void)slot_data_set_id(d.checkpoint, sizeof d.checkpoint, "start");
    d.act = 1;
    d.play_time = s->play_time;
    d.saved_at = (Sint64)s->ticks;   /* the lab's clock: its tick count */
    const int len = slot_encode(&d, s->text[slot], (int)sizeof s->text[slot]);
    s->text_len[slot] = len > 0 ? len : 0;
    note_slot(s, slot);
    s->saves++;
    flash(s, slot, FLASH_SAVE);
    lab_emit(t, EVT_LAB_PING, slot, card_x(slot));
}

static void load_slot(LabSaveSlots *s, const LabTick *t, int slot)
{
    SlotData d;
    slot_data_clear(&d, 0);
    if (s->text_len[slot] == 0 || slot_decode(&d, s->text[slot], LAB_GAME_VERSION) != SLOT_OK) {
        s->refused++;   /* empty or damaged: the world stays as it is */
        flash(s, slot, FLASH_BAD);
        lab_emit(t, EVT_LAB_BOOM, slot, card_x(slot));
        return;
    }
    /* By NAME, with a fallback for a value an older slot lacks. */
    s->lamp = slot_data_get(&d, "lamp", 0) != 0;
    s->coins = SDL_max(0, slot_data_get(&d, "coins", 0));
    s->door = slot_data_get(&d, "door", 0) != 0;
    s->play_time = (float)d.play_time;
    s->loads++;
    flash(s, slot, FLASH_LOAD);
    lab_emit(t, EVT_LAB_PING, slot + LAB_SLOT_COUNT, card_x(slot));
}

static void clear_slot(LabSaveSlots *s, int slot)
{
    SDL_memset(s->text[slot], 0, sizeof s->text[slot]);
    s->text_len[slot] = 0;
    note_slot(s, slot);
    flash(s, slot, FLASH_CLEAR);
}

/* Cuts the slot's text in half, as a crash in the middle of a careless
 * write would (save_slots_save never leaves one: it writes a temp first). */
static void damage_slot(LabSaveSlots *s, const LabTick *t, int slot)
{
    if (s->text_len[slot] == 0) return;
    s->text_len[slot] /= 2;
    SDL_memset(s->text[slot] + s->text_len[slot], 0, sizeof s->text[slot] - (size_t)s->text_len[slot]);
    note_slot(s, slot);
    flash(s, slot, FLASH_BAD);
    lab_emit(t, EVT_LAB_BOOM, slot, card_x(slot));
}

/* True on the tick 'now' first goes past +PRESS_AT (sign 1) or -PRESS_AT (-1). */
static bool went(float now, float prev, float sign)
{
    return now * sign > PRESS_AT && prev * sign <= PRESS_AT;
}

/* A click on a card: picks it, and does what the button under it says.
 * Returns true if the click was on a card (so it is not also FIRE). */
static bool click(LabSaveSlots *s, const LabTick *t)
{
    const Input *in = t->in;
    if (!in->mouse_pressed[INPUT_MOUSE_LEFT]) return false;
    for (int i = 0; i < LAB_SLOT_COUNT; i++) {
        if (SDL_fabsf(in->mouse_x - card_x(i)) > CARD_W * 0.5f || SDL_fabsf(in->mouse_y - CARD_Y) > CARD_H * 0.5f) continue;
        s->pick = i;
        for (int b = 0; b < BUTTON_COUNT; b++) {
            const Vec2 at = button_at(i, b);
            if (SDL_fabsf(in->mouse_x - at.x) > BUTTON_W * 0.5f || SDL_fabsf(in->mouse_y - at.y) > BUTTON_H * 0.5f) continue;
            if (b == BUTTON_SAVE) save_slot(s, t, i);
            else if (b == BUTTON_LOAD) load_slot(s, t, i);
            else clear_slot(s, i);
        }
        return true;
    }
    return false;
}

void lab_save_slots_update(LabSaveSlots *s, const LabTick *t)
{
    const Input *in = t->in;
    s->ticks++;
    s->play_time += t->dt;
    s->flash = SDL_max(0.0f, s->flash - t->dt / FLASH_TIME);

    /* FIRE (Space, or a click off the cards) turns the lamp; ALT adds a coin. */
    const bool on_card = click(s, t);
    if (input_pressed(in, ACTION_FIRE) && !(on_card && in->from_mouse[ACTION_FIRE])) {
        s->lamp = !s->lamp;
        lab_emit(t, EVT_LAB_PING, 10, WORLD_X);
    }
    if (input_pressed(in, ACTION_ALT)) {
        s->coins++;
        lab_emit(t, EVT_LAB_PING, 11, WORLD_X);
    }
    s->door = s->coins >= DOOR_COINS;

    /* The arrows pick, save and load; S clears, D damages. */
    const float lx = in->axis[AXIS_LOOK_X], ly = in->axis[AXIS_LOOK_Y];
    if (went(lx, s->prev_look_x, -1.0f)) s->pick = (s->pick + LAB_SLOT_COUNT - 1) % LAB_SLOT_COUNT;
    if (went(lx, s->prev_look_x, 1.0f)) s->pick = (s->pick + 1) % LAB_SLOT_COUNT;
    if (went(ly, s->prev_look_y, -1.0f)) save_slot(s, t, s->pick);
    if (went(ly, s->prev_look_y, 1.0f)) load_slot(s, t, s->pick);
    if (went(in->move_y, s->prev_move_y, 1.0f)) clear_slot(s, s->pick);
    if (went(in->move_x, s->prev_move_x, 1.0f)) damage_slot(s, t, s->pick);
    s->prev_look_x = lx;
    s->prev_look_y = ly;
    s->prev_move_x = in->move_x;
    s->prev_move_y = in->move_y;
}

/* ---- Drawing ------------------------------------------------------------- */

/* The world: the lamp, the coins, the door and the time played. */
static void draw_world(const LabSaveSlots *s, Renderer *r)
{
    neon_panel(r, vec2(WORLD_X, WORLD_Y), vec2(WORLD_W, WORLD_H), FRAME, 0.5f);
    const float top = WORLD_Y - WORLD_H * 0.5f;
    font_draw_text(r, "THE WORLD", vec2(WORLD_X, top + 30.0f), 30.0f, FONT_ALIGN_CENTER, FRAME);

    const Vec2 lamp = vec2(WORLD_X, top + 150.0f);
    if (s->lamp) renderer_glow(r, lamp, 120.0f, color_scale(LAMP_ON, 0.6f));
    neon_ring(r, lamp, 50.0f, 32, LINE_WIDTH, s->lamp ? LAMP_ON : color_scale(TEXT, 0.4f));
    font_draw_text(r, s->lamp ? "LAMP: ON" : "LAMP: OFF", vec2(WORLD_X, top + 220.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);

    /* The coins in rows of eight. */
    for (int i = 0; i < s->coins && i < 32; i++) {
        const int column = i % 8, row = i / 8;   /* whole-number division on purpose: the row */
        const Vec2 at = vec2(WORLD_X - 175.0f + 50.0f * (float)column, top + 285.0f + 46.0f * (float)row);
        neon_ring(r, at, 16.0f, 16, LINE_WIDTH, LAMP_ON);
    }
    char line[64];   /* snprintf never writes past 'sizeof line' bytes */
    snprintf(line, sizeof line, "COINS: %d", s->coins);
    font_draw_text(r, line, vec2(WORLD_X, top + 400.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);

    /* The door: a frame, its leaf swung open once enough coins are in. */
    const Vec2 door = vec2(WORLD_X, top + 490.0f);
    neon_panel(r, door, vec2(70.0f, 90.0f), s->door ? GOOD : color_scale(TEXT, 0.5f), s->door ? 0.0f : 0.6f);
    if (s->door) {   /* the leaf, swung out on its left hinge */
        const Vec2 leaf[4] = { { -35.0f, -45.0f }, { -35.0f, 45.0f }, { -80.0f, 58.0f }, { -80.0f, -32.0f } };
        neon_poly(r, leaf, 4, door, LINE_WIDTH, GOOD);
    }
    char when[16];
    slot_time_text((double)s->play_time, when, sizeof when);
    font_draw_text(r, s->door ? "DOOR: OPEN" : "DOOR: SHUT", vec2(WORLD_X, top + 550.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);
    snprintf(line, sizeof line, "PLAYED %s", when);
    font_draw_text(r, line, vec2(WORLD_X, top + 590.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);
}

static const char *status_words(int status)
{
    switch (status) {
    case SLOT_OK:      return "OK";
    case SLOT_DAMAGED: return "DAMAGED: LOAD REFUSED";
    case SLOT_TOO_NEW: return "FROM A NEWER GAME";
    default:           return "EMPTY";
    }
}

/* What the slot holds: its summary, and its values, decoded from its text. */
static void draw_card_body(const LabSaveSlots *s, Renderer *r, int i, float x, float y)
{
    const SlotSummary *sum = &s->summary[i];
    char line[96];
    font_draw_text(r, status_words(sum->status), vec2(x, y), TEXT_SIZE, FONT_ALIGN_CENTER, sum->status == SLOT_OK ? GOOD : sum->status == SLOT_EMPTY ? HELP : BAD);
    y += 40.0f;
    if (sum->status == SLOT_OK) {
        font_draw_text(r, sum->label, vec2(x, y), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);
        char when[16];
        slot_time_text(sum->play_time, when, sizeof when);
        snprintf(line, sizeof line, "ACT %d  SCENE %s", sum->act, sum->scene);
        font_draw_text(r, line, vec2(x, y + 32.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);
        snprintf(line, sizeof line, "PLAYED %s", when);
        font_draw_text(r, line, vec2(x, y + 64.0f), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);
        snprintf(line, sizeof line, "SAVED AT TICK %lld", (long long)sum->saved_at);
        font_draw_text(r, line, vec2(x, y + 96.0f), TEXT_SIZE, FONT_ALIGN_CENTER, HELP);
        /* The values themselves: decoded again from the text (pure, on the stack). */
        SlotData d;
        slot_data_clear(&d, 0);
        if (slot_decode(&d, s->text[i], LAB_GAME_VERSION) == SLOT_OK) {
            for (int v = 0; v < d.value_count && v < 6; v++) {
                snprintf(line, sizeof line, "%s  %d", d.values[v].name, d.values[v].value);
                font_draw_text(r, line, vec2(x, y + 144.0f + 30.0f * (float)v), TEXT_SIZE, FONT_ALIGN_CENTER, TEXT);
            }
        }
    }
    if (s->text_len[i] > 0) {
        snprintf(line, sizeof line, "%d BYTES OF TEXT", s->text_len[i]);
        font_draw_text(r, line, vec2(x, BUTTON_Y - 70.0f), TEXT_SIZE, FONT_ALIGN_CENTER, HELP);
    }
}

static void draw_card(const LabSaveSlots *s, Renderer *r, int i, bool latest)
{
    const float x = card_x(i), top = CARD_Y - CARD_H * 0.5f;
    const bool picked = s->pick == i;
    const float glow = (s->flash_slot == i) ? s->flash : 0.0f;
    const Color flash_color = s->flash_kind == FLASH_BAD ? BAD : s->flash_kind == FLASH_SAVE ? GOOD : PICKED;
    Color frame = picked ? PICKED : color_scale(FRAME, 0.6f);
    if (glow > 0.0f) frame = color_scale(flash_color, 1.0f + glow);
    neon_panel(r, vec2(x, CARD_Y), vec2(CARD_W, CARD_H), frame, 0.55f);

    char line[32];
    snprintf(line, sizeof line, "SLOT %d", i + 1);
    font_draw_text(r, line, vec2(x, top + 30.0f), 30.0f, FONT_ALIGN_CENTER, picked ? PICKED : FRAME);
    if (latest) font_draw_text(r, "> CONTINUE <", vec2(x, top + 78.0f), TEXT_SIZE, FONT_ALIGN_CENTER, GOOD);
    draw_card_body(s, r, i, x, top + 125.0f);

    for (int b = 0; b < BUTTON_COUNT; b++) {
        const Vec2 at = button_at(i, b);
        neon_panel(r, at, vec2(BUTTON_W, BUTTON_H), color_scale(FRAME, 0.7f), 0.3f);
        font_draw_text(r, BUTTON_WORDS[b], vec2(at.x, at.y - 8.0f), 16.0f, FONT_ALIGN_CENTER, TEXT);
    }
}

void lab_save_slots_draw(const LabSaveSlots *s, Renderer *r, float alpha, float time)
{
    (void)alpha;   /* nothing here moves smoothly between ticks */
    (void)time;
    draw_world(s, r);
    const int latest = slot_latest(s->summary, LAB_SLOT_COUNT);
    for (int i = 0; i < LAB_SLOT_COUNT; i++) draw_card(s, r, i, i == latest);
    const float mid = (float)GAME_WIDTH * 0.5f;
    font_draw_text(r, "FIRE: LAMP   ALT: A COIN   ARROWS < >: PICK A SLOT   UP: SAVE   DOWN: LOAD",
                   vec2(mid, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
    font_draw_text(r, "S: CLEAR   D: DAMAGE   OR CLICK A BUTTON ON A CARD",
                   vec2(mid, HELP_Y + 34.0f), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
    font_draw_text(r, "NO FILES HERE: EACH SLOT IS THE TEXT ITS FILE WOULD HOLD. SAVE ENCODES INTO IT. LOAD DECODES IT.",
                   vec2(mid, HELP_Y + 68.0f), HELP_SIZE, FONT_ALIGN_CENTER, HELP);
}

/* ---- The bot ------------------------------------------------------------- */

/* What the bot does at each step of its round (one step every STEP ticks). */
enum { BOT_LAMP, BOT_COIN, BOT_RIGHT, BOT_LEFT, BOT_SAVE, BOT_LOAD, BOT_DAMAGE, BOT_CLEAR, BOT_CLICK_LOAD, BOT_WAIT };
static const int BOT_STEPS[] = {
    BOT_LAMP, BOT_COIN, BOT_COIN, BOT_SAVE,                 /* slot 1: lamp lit, two coins */
    BOT_RIGHT, BOT_COIN, BOT_LAMP, BOT_SAVE,                /* slot 2: dark, three coins, the door open */
    BOT_RIGHT, BOT_COIN, BOT_COIN, BOT_SAVE, BOT_DAMAGE,    /* slot 3: saved, then cut in half */
    BOT_LOAD,                                               /* refused: the world stays */
    BOT_LEFT, BOT_LEFT, BOT_LOAD, BOT_WAIT,                 /* slot 1 back: two coins, the lamp lit */
    BOT_CLICK_LOAD, BOT_WAIT,                               /* a click on slot 2's LOAD */
    BOT_CLEAR, BOT_WAIT, BOT_LEFT, BOT_WAIT, BOT_WAIT,      /* slot 2 cleared; back to slot 1 */
};
enum { BOT_STEP_COUNT = sizeof BOT_STEPS / sizeof BOT_STEPS[0], BOT_STEP = 30, BOT_HOLD = 4 };

void lab_save_slots_bot(const LabSaveSlots *s, Input *in, Uint64 tick)
{
    (void)s;   /* the round is fixed: the state follows from it */
    const int step = BOT_STEPS[(tick / BOT_STEP) % BOT_STEP_COUNT];
    const bool hold = tick % BOT_STEP < BOT_HOLD;   /* a short press at the start of each step */
    in->mouse_pressed[INPUT_MOUSE_LEFT] = false;
    if (!hold) return;
    switch (step) {
    case BOT_LAMP:   in->down[ACTION_FIRE] = true; break;
    case BOT_COIN:   in->down[ACTION_ALT] = true; break;
    case BOT_RIGHT:  in->axis[AXIS_LOOK_X] = 1.0f; break;
    case BOT_LEFT:   in->axis[AXIS_LOOK_X] = -1.0f; break;
    case BOT_SAVE:   in->axis[AXIS_LOOK_Y] = -1.0f; break;
    case BOT_LOAD:   in->axis[AXIS_LOOK_Y] = 1.0f; break;
    case BOT_DAMAGE: in->axis[AXIS_MOVE_X] = 1.0f; break;
    case BOT_CLEAR:  in->axis[AXIS_MOVE_Y] = 1.0f; break;
    case BOT_CLICK_LOAD: {
        const Vec2 at = button_at(1, BUTTON_LOAD);
        in->mouse_x = at.x;
        in->mouse_y = at.y;
        in->mouse_pressed[INPUT_MOUSE_LEFT] = tick % BOT_STEP == 0;   /* one tick: a click */
        break;
    }
    default: break;
    }
}
