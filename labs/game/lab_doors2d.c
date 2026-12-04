/* =============================================================================
 * game/lab_doors2d.c: the DOORS2D lab (see lab_doors2d.h)
 *
 * The rules: the table of rooms and doors is built once in start
 * (places2_add_place, places2_add_door); each tick the square walks, kept
 * inside its room's bounds (places2_keep_inside), and its box goes to
 * travel2_tick, whose step is turned into sounds and the square's move to
 * the arrival point. Each room's bounds are in screen units, so a room is
 * drawn where its numbers say; the rooms do not share a space (they are
 * places of their own: the vault and the study overlap on the screen, and
 * only the one being played is drawn).
 * ============================================================================= */

#include "game/lab_doors2d.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/math.h"
#include "render/font.h"
#include "render/neon.h"

/* The rooms, in the order they are added (their numbers in the table). */
enum { ROOM_HALL, ROOM_STUDY, ROOM_VAULT, ROOM_COUNT };
static const char *const ROOM_NAMES[ROOM_COUNT] = { "HALL", "STUDY", "VAULT" };

/* The lab's numbers: screen units and seconds. */
static const int   VAULT_KEY    = 1;        /* the key number the vault's door needs */
static const float HALF         = 22.0f;    /* the square's half size */
static const float SPEED        = 440.0f;   /* units a second at a full push */
static const float PICK_RANGE   = 70.0f;    /* FIRE picks the key up from this near */
static const float FLASH_TIME   = 0.5f;     /* a bump's red flash, seconds */
static const float LINE_WIDTH   = 3.0f;
static const float NAME_SIZE    = 34.0f;    /* the room's name over its top-left corner */
static const float LABEL_SIZE   = 20.0f;    /* a door's "TO ..." */
static const float HELP_Y       = 1010.0f;
static const float HELP_SIZE    = 22.0f;
static const float BOT_NEAR     = 6.0f;     /* the bot stops pushing this near its target */
static const float BOT_STEP_OUT = 90.0f;    /* how far it steps out of a disarmed door */
static const float BOT_LOOK     = 1.2f;     /* seconds it walks to a room's middle before its next door */

/* The rooms' bounds and where each door is (screen units, each room's own). */
static const Vec2 HALL_LO = { 460, 200 },  HALL_HI = { 1460, 940 };
static const Vec2 STUDY_LO = { 610, 300 }, STUDY_HI = { 1310, 840 };
static const Vec2 VAULT_LO = { 710, 340 }, VAULT_HI = { 1210, 800 };
static const Vec2 KEY_AT = { 1150, 700 };   /* the key, in the study */

/* Colours: art direction, so they stay in code. */
static const Color WALL      = { 0.3f, 0.75f, 1.0f, 1.0f };
static const Color DOOR_OPEN = { 0.45f, 1.0f, 0.6f, 1.0f };
static const Color DOOR_SHUT = { 1.0f, 0.3f, 0.3f, 1.0f };
static const Color DISARMED  = { 0.6f, 0.6f, 0.7f, 1.0f };
static const Color PLAYER    = { 1.0f, 0.85f, 0.3f, 1.0f };
static const Color KEY_COLOR = { 1.0f, 0.75f, 0.2f, 1.0f };
static const Color TEXT      = { 0.55f, 0.7f, 0.85f, 1.0f };
static const Color FADE      = { 0.0f, 0.0f, 0.0f, 1.0f };

/* The map in the corner: each room's box on it (screen units). */
static const Vec2 MAP_LO[ROOM_COUNT] = { { 1600, 250 }, { 1730, 265 }, { 1625, 150 } };
static const Vec2 MAP_HI[ROOM_COUNT] = { { 1720, 340 }, { 1810, 325 }, { 1695, 240 } };

void lab_doors2d_start(LabDoors2d *s, Uint64 seed)
{
    (void)seed;   /* no randomness: the rooms are fixed */
    Places2 *ps = &s->places;
    places2_init(ps);
    const int hall = places2_add_place(ps, HALL_LO, HALL_HI, -1);
    const int study = places2_add_place(ps, STUDY_LO, STUDY_HI, -1);
    const int vault = places2_add_place(ps, VAULT_LO, VAULT_HI, -1);
    /* Each arrival point is IN the door back (the re-arm rule keeps it from
     * taking the square straight back). */
    (void)places2_add_door(ps, hall, vec2(1420, 510), vec2(1460, 630), study, vec2(632, 570), vec2(1, 0), 0);
    (void)places2_add_door(ps, study, vec2(610, 510), vec2(650, 630), hall, vec2(1438, 570), vec2(-1, 0), 0);
    (void)places2_add_door(ps, hall, vec2(900, 200), vec2(1020, 240), vault, vec2(960, 778), vec2(0, -1), VAULT_KEY);
    (void)places2_add_door(ps, vault, vec2(900, 760), vec2(1020, 800), hall, vec2(960, 222), vec2(0, 1), 0);
    travel2_start(&s->trip, hall, NULL);
    s->pos = s->prev_pos = vec2(700, 700);
    s->facing = vec2(1, 0);
    s->came_from = -1;
}

/* The square's box now. */
static void box_of(Vec2 p, Vec2 *lo, Vec2 *hi)
{
    *lo = vec2(p.x - HALF, p.y - HALF);
    *hi = vec2(p.x + HALF, p.y + HALF);
}

/* MOVE walks the square, kept inside its room (a push longer than 1, a
 * diagonal on keys, is cut to 1). */
static void walk(LabDoors2d *s, const Input *in, float dt)
{
    Vec2 push = vec2(in->move_x, in->move_y);
    const float len = vec2_length(push);
    if (len <= 0.01f) return;
    if (len > 1.0f) push = vec2_scale(push, 1.0f / len);
    s->facing = vec2_scale(push, 1.0f / vec2_length(push));   /* a unit vector: the way, not the speed */
    s->pos = places2_keep_inside(&s->places, s->trip.place, vec2_add(s->pos, vec2_scale(push, SPEED * dt)), HALF);
}

/* What a step of the trip means here: sounds, the square put down in the new room. */
static void take_step(LabDoors2d *s, const LabTick *t, Travel2Step step)
{
    switch (step.kind) {
    case TRAVEL2_LOCKED:
        s->bumps++;
        s->bump_flash = 1.0f;
        lab_emit(t, EVT_LAB_BOOM, step.door, s->pos.x);
        break;
    case TRAVEL2_LEAVING:
        s->came_from = s->places.doors[step.door].place;
        lab_emit(t, EVT_LAB_PING, step.door, s->pos.x);
        break;
    case TRAVEL2_ARRIVED: {
        const Door2 *d = &s->places.doors[step.door];
        s->pos = s->prev_pos = d->arrive;   /* both: the drawing does not slide it across the room */
        if (d->facing.x != 0.0f || d->facing.y != 0.0f) s->facing = d->facing;
        s->trips++;
        s->in_room = 0.0f;
        break;
    }
    default:
        break;
    }
}

void lab_doors2d_update(LabDoors2d *s, const LabTick *t)
{
    s->prev_pos = s->pos;
    s->bump_flash = SDL_max(0.0f, s->bump_flash - t->dt / FLASH_TIME);
    s->in_room += t->dt;
    if (!travel2_frozen(&s->trip)) walk(s, t->in, t->dt);

    if (input_pressed(t->in, ACTION_FIRE) && !s->key_taken && s->trip.place == ROOM_STUDY &&
        vec2_length(vec2_sub(s->pos, KEY_AT)) <= PICK_RANGE) {
        s->key_taken = true;
        s->keys = keys2_with(s->keys, VAULT_KEY);
        lab_emit(t, EVT_LAB_PING, 100, s->pos.x);
    }

    Vec2 lo, hi;
    box_of(s->pos, &lo, &hi);
    take_step(s, t, travel2_tick(&s->trip, &s->places, lo, hi, s->keys, t->dt));
}

/* The four walls of a box. */
static void draw_box(Renderer *r, Vec2 lo, Vec2 hi, float width, Color c)
{
    const Vec2 corners[4] = { lo, { hi.x, lo.y }, hi, { lo.x, hi.y } };
    neon_poly(r, corners, 4, vec2(0.0f, 0.0f), width, c);
}

/* One door of the room: a bar on the wall (green open, red locked, grey
 * dashed while disarmed) and the room it leads to written beside it. */
static void draw_door(const LabDoors2d *s, Renderer *r, int k)
{
    const Door2 *d = &s->places.doors[k];
    const bool locked = !keys2_has(s->keys, d->key);
    const bool disarmed = (s->trip.disarmed & ((Uint64)1 << (unsigned)k)) != 0;
    Color c = locked ? color_scale(DOOR_SHUT, 1.0f + s->bump_flash) : DOOR_OPEN;
    const Vec2 mid = places2_door_center(&s->places, k);
    renderer_rect(r, mid, d->hi.x - d->lo.x, d->hi.y - d->lo.y, color_scale(c, 0.25f));
    if (disarmed) {
        c = DISARMED;
        const Vec2 corners[5] = { d->lo, { d->hi.x, d->lo.y }, d->hi, { d->lo.x, d->hi.y }, d->lo };
        for (int i = 0; i < 4; i++) neon_dashed_line(r, corners[i], corners[i + 1], LINE_WIDTH, c, 10.0f, 8.0f);
    } else {
        draw_box(r, d->lo, d->hi, LINE_WIDTH * 1.5f, c);
    }
    /* The label sits beside the door, out of the way of a square arriving
     * in it: under a door in a side wall (on the room's side), to the right
     * of one in the top or bottom wall. */
    const Place2 *p = &s->places.places[d->place];
    const Vec2 toward = vec2_sub(vec2_scale(vec2_add(p->lo, p->hi), 0.5f), mid);   /* to the room's middle */
    const bool sideways = SDL_fabsf(toward.x) > SDL_fabsf(toward.y);
    const Vec2 at = sideways ? vec2(toward.x > 0 ? d->lo.x + 8.0f : d->hi.x - 8.0f, d->hi.y + 10.0f)
                             : vec2(d->hi.x + 14.0f, mid.y - LABEL_SIZE * 0.5f);
    const FontAlign align = (sideways && toward.x < 0) ? FONT_ALIGN_RIGHT : FONT_ALIGN_LEFT;
    char text[48];
    snprintf(text, sizeof text, "TO %s%s%s", ROOM_NAMES[d->to], locked ? " - LOCKED" : "", disarmed ? " - DISARMED" : "");
    font_draw_text(r, text, at, LABEL_SIZE, align, c);
}

/* The key in the study: a ring and a toothed bar, glowing. */
static void draw_key(Renderer *r, float time)
{
    const float pulse = 0.75f + 0.25f * SDL_sinf(time * 4.0f);
    renderer_glow(r, KEY_AT, 60.0f, color_scale(KEY_COLOR, 0.25f * pulse));
    neon_ring(r, vec2(KEY_AT.x - 18.0f, KEY_AT.y), 10.0f, 16, LINE_WIDTH, KEY_COLOR);
    neon_line(r, vec2(KEY_AT.x - 8.0f, KEY_AT.y), vec2(KEY_AT.x + 22.0f, KEY_AT.y), LINE_WIDTH, KEY_COLOR);
    neon_line(r, vec2(KEY_AT.x + 14.0f, KEY_AT.y), vec2(KEY_AT.x + 14.0f, KEY_AT.y + 9.0f), LINE_WIDTH, KEY_COLOR);
    neon_line(r, vec2(KEY_AT.x + 22.0f, KEY_AT.y), vec2(KEY_AT.x + 22.0f, KEY_AT.y + 9.0f), LINE_WIDTH, KEY_COLOR);
}

/* The map in the corner: the three rooms, the one played bright, lines for the doors' links. */
static void draw_map(const LabDoors2d *s, Renderer *r)
{
    for (int i = 0; i < ROOM_COUNT; i++) {
        const bool here = s->trip.place == i;
        const Color c = here ? WALL : color_scale(WALL, 0.35f);
        draw_box(r, MAP_LO[i], MAP_HI[i], here ? 2.5f : 1.5f, c);
        const Vec2 mid = vec2_scale(vec2_add(MAP_LO[i], MAP_HI[i]), 0.5f);
        font_draw_text(r, ROOM_NAMES[i], vec2(mid.x, mid.y - 7.0f), 14.0f, FONT_ALIGN_CENTER, c);
    }
    font_draw_text(r, "MAP", vec2(MAP_LO[ROOM_HALL].x, MAP_HI[ROOM_HALL].y + 12.0f), 14.0f, FONT_ALIGN_LEFT, TEXT);
}

void lab_doors2d_draw(const LabDoors2d *s, Renderer *r, float alpha, float time)
{
    const int room = s->trip.place;
    const Place2 *p = &s->places.places[room];
    draw_box(r, p->lo, p->hi, LINE_WIDTH, WALL);
    font_draw_text(r, ROOM_NAMES[room], vec2(p->lo.x, p->lo.y - NAME_SIZE - 12.0f), NAME_SIZE, FONT_ALIGN_LEFT, WALL);
    for (int k = 0; k < s->places.door_count; k++) {
        if (s->places.doors[k].place == room) draw_door(s, r, k);
    }
    if (room == ROOM_STUDY && !s->key_taken) {
        draw_key(r, time);
        if (vec2_length(vec2_sub(s->pos, KEY_AT)) <= PICK_RANGE) {
            font_draw_text(r, "FIRE: TAKE THE KEY", vec2(KEY_AT.x, KEY_AT.y + 40.0f), LABEL_SIZE, FONT_ALIGN_CENTER, KEY_COLOR);
        }
    }

    /* The square, blended between ticks, and a tick showing the way it faces. */
    const Vec2 at = vec2_lerp(s->prev_pos, s->pos, alpha);
    neon_ngon(r, at, HALF * 1.41421356f, 4, SDL_PI_F * 0.25f, LINE_WIDTH, PLAYER);
    neon_line(r, at, vec2_add(at, vec2_scale(s->facing, HALF * 1.6f)), LINE_WIDTH, PLAYER);

    draw_map(s, r);
    char text[96];
    snprintf(text, sizeof text, "MOVE: WALK   FIRE: TAKE THE KEY   KEY: %s   DOORS: %d   BUMPS: %d",
             s->key_taken ? "YES" : "NO", s->trips, s->bumps);
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, HELP_Y), HELP_SIZE, FONT_ALIGN_CENTER, TEXT);

    places2_draw_fade(r, travel2_fade(&s->trip, alpha), FADE);
}

/* The middle of the room the square is in. */
static Vec2 room_middle(const LabDoors2d *s)
{
    const Place2 *p = &s->places.places[s->trip.place];
    return vec2_scale(vec2_add(p->lo, p->hi), 0.5f);
}

/* Where the bot walks to go through door 'k': its middle, or, while the
 * door is disarmed (the square arrived standing in it), a step out of it
 * into the room first, so it is armed again. */
static Vec2 door_goal(const LabDoors2d *s, int k)
{
    const Vec2 mid = places2_door_center(&s->places, k);
    if ((s->trip.disarmed & ((Uint64)1 << (unsigned)k)) == 0) return mid;
    const Place2 *p = &s->places.places[s->places.doors[k].place];
    const Vec2 in = vec2_sub(vec2_scale(vec2_add(p->lo, p->hi), 0.5f), mid);
    return vec2_add(mid, vec2_scale(in, BOT_STEP_OUT / SDL_max(vec2_length(in), 1.0f)));
}

/* Where the bot heads now: the locked door once, then the key, then round
 * the rooms (from the hall: the room it did not just come from; in the
 * others, to the middle first for a moment, then back). */
static Vec2 bot_target(const LabDoors2d *s, bool *want_fire)
{
    *want_fire = false;
    switch (s->trip.place) {
    case ROOM_HALL:
        if (!s->key_taken) return door_goal(s, s->bumps == 0 ? 2 : 0);
        return door_goal(s, s->came_from == ROOM_VAULT ? 0 : 2);
    case ROOM_STUDY:
        if (!s->key_taken) {
            *want_fire = vec2_length(vec2_sub(s->pos, KEY_AT)) <= PICK_RANGE * 0.5f;
            return KEY_AT;
        }
        return s->in_room < BOT_LOOK ? room_middle(s) : door_goal(s, 1);
    default:
        return s->in_room < BOT_LOOK ? room_middle(s) : door_goal(s, 3);
    }
}

void lab_doors2d_bot(const LabDoors2d *s, Input *in, Uint64 tick)
{
    bool fire = false;
    const Vec2 to = vec2_sub(bot_target(s, &fire), s->pos);
    const float len = vec2_length(to);
    if (len > BOT_NEAR) {
        in->axis[AXIS_MOVE_X] = to.x / len;
        in->axis[AXIS_MOVE_Y] = to.y / len;
    }
    in->down[ACTION_FIRE] = fire && (tick % 6) < 3;   /* taps: a press is a change from up to down */
}
