/* =============================================================================
 * game/lab_people2d.c: the PEOPLE2D lab (see lab_people2d.h)
 *
 * The town is text (physics/tilemap.h): '#' walls, letters for the places
 * people go (a..h their homes and work, w the well, s the market...),
 * digits for the goal's spots, P where the diamond starts. Each person's
 * schedule is a row of the SCHEDULES table: a place letter, an hour, a
 * facing and a bark; start turns the letters into points (tilemap_find)
 * and the hours into seconds of the lab's day.
 *
 * The rules (start / update) are pure, as every lab's: the clock is the
 * lab's own, advanced by dt; the people's pool is told the time of day each
 * tick (people2d_tick); their events are read once after it.
 * ============================================================================= */

#include "game/lab_people2d.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/math.h"
#include "render/font.h"
#include "render/neon.h"

/* The lab's numbers: screen units and seconds. */
static const float CELL         = 56.0f;     /* a town cell's side */
static const float TOWN_X       = 120.0f;    /* the town's top-left corner on the screen */
static const float TOWN_Y       = 150.0f;
static const float HOUR         = 6.0f;      /* lab seconds in an hour of the town's day */
static const float START_HOUR   = 6.0f;      /* the clock when the lab starts */
static const float PLAYER_HALF  = 15.0f;     /* the diamond's half size (as tilemap_move takes it) */
static const float PLAYER_SPEED = 230.0f;    /* units a second at a full push */
static const float PLAYER_TURN  = 9.0f;      /* the diamond's turn, radians a second */
static const float BARK_TIME    = 3.0f;      /* seconds a bark stays up */
static const float LINE_WIDTH   = 3.0f;
static const float LABEL_SIZE   = 15.0f;
static const float BARK_SIZE    = 17.0f;
static const float HELP_Y       = 1010.0f;
static const float HELP_SIZE    = 20.0f;

/* The town: 30 x 15 cells. */
static const char *const TOWN[] = {
    "##############################",
    "#....#.....#.........#.......#",
    "#.a..#..b..#....c....#...d...#",
    "#....#.....#.........#.......#",
    "##.###.#####.###.#####.###.###",
    "#............................#",
    "#..w..........1.........f....#",
    "#......#####......#####......#",
    "#..2...#.e.#..s...#.t.#...3..#",
    "#......#...#......#...#......#",
    "#......##.##..P...##.##......#",
    "#............................#",
    "####.#######..4...######.#####",
    "#.g......#....m.....#..h....5#",
    "##############################",
};
enum { TOWN_ROWS = sizeof TOWN / sizeof TOWN[0] };

/* The places' names, drawn faint beside their letter's cell. */
typedef struct Place { char mark; const char *name; } Place;
static const Place PLACES[] = {
    { 'a', "ANNA" }, { 'b', "CORA" }, { 'c', "CHAPEL" }, { 'd', "DIRK" }, { 'e', "BAKERY" },
    { 'g', "ELSA" }, { 'h', "FINN" }, { 'm', "HALL" }, { 's', "MARKET" }, { 't', "TAVERN" },
    { 'w', "WELL" }, { 'f', "FIELD" },
};
enum { PLACE_COUNT = sizeof PLACES / sizeof PLACES[0] };

/* The goal's numbered spots, in the order ALT steps through them. */
static const char GOAL_MARKS[] = "12345";
enum { GOAL_COUNT = sizeof GOAL_MARKS - 1 };   /* less the string's closing '\0' */

/* The barks: line ids are indexes into this table (vector-font words only). */
static const char *const BARKS[] = {
    "HOME AT LAST", "WATER IS COLD", "FRESH APPLES!", "AMEN", "BREAD IS UP!", "WARM LOAVES!",
    "BACK TO THE OVEN", "ONE MORE ROUND", "MORNING BELL", "THE CROPS LOOK GOOD", "OFF TO WORK",
    "COUNCIL AT ONE", "ALE!", "THE HALL IS OPEN", "LOVELY DAY", "WHAT A PRICE!", "SING ALONG!",
};
enum { BARK_COUNT = sizeof BARKS / sizeof BARKS[0] };

/* One stop of a schedule as written here: a place letter, its hour, which
 * way to face there (radians: 0 east, +pi/2 south) and its bark. */
typedef struct LabStop { char mark; float hour; float facing; int bark; } LabStop;
enum { LAB_PEOPLE = 6, LAB_STOPS = 4 };
static const float S = 1.5707964f;   /* a quarter turn: pi / 2 */
static const LabStop SCHEDULES[LAB_PEOPLE][LAB_STOPS] = {
    { { 'a', 21.0f, S, 0 },  { 'w', 7.0f, -S, 1 },     { 's', 9.0f, S, 2 },     { 'c', 17.0f, -S, 3 } },
    { { 'e', 5.0f, S, 4 },   { 's', 8.0f, 0.0f, 5 },   { 'e', 12.0f, S, 6 },    { 't', 19.0f, -S, 7 } },
    { { 'b', 22.0f, S, 0 },  { 'c', 6.5f, -S, 8 },     { 'f', 9.0f, 0.0f, 9 },  { 'w', 15.0f, S, 14 } },
    { { 'd', 23.0f, S, 0 },  { 'f', 6.2f, S, 10 },     { 'm', 13.0f, -S, 11 },  { 't', 18.0f, 0.0f, 12 } },
    { { 'g', 20.0f, -S, 0 }, { 'm', 7.8f, S, 13 },     { 's', 12.0f, 0.0f, 15 },{ 'w', 16.0f, -S, 14 } },
    { { 'h', 22.5f, -S, 0 }, { 'f', 6.8f, 0.0f, 10 },  { 's', 14.0f, S, 15 },   { 't', 20.0f, S, 16 } },
};

/* Colours: art direction, so they stay in code. One for each person. */
static const Color PEOPLE_COLORS[LAB_PEOPLE] = {
    { 1.0f, 0.45f, 0.7f, 1.0f }, { 1.0f, 0.8f, 0.3f, 1.0f }, { 0.4f, 1.0f, 0.55f, 1.0f },
    { 0.45f, 0.75f, 1.0f, 1.0f }, { 0.85f, 0.5f, 1.0f, 1.0f }, { 1.0f, 0.55f, 0.35f, 1.0f },
};
static const Color WALL_LINE = { 0.25f, 0.55f, 0.95f, 1.0f };
static const Color WALL_FILL = { 0.03f, 0.05f, 0.12f, 1.0f };
static const Color LABEL     = { 0.3f, 0.38f, 0.5f, 1.0f };
static const Color PLAYER    = { 0.95f, 1.0f, 0.95f, 1.0f };
static const Color GOAL      = { 0.3f, 1.0f, 0.9f, 1.0f };
static const Color BARK      = { 1.0f, 1.0f, 0.85f, 1.0f };
static const Color HELP      = { 0.55f, 0.7f, 0.85f, 1.0f };

/* The day's length, seconds. */
static float day_length(void) { return 24.0f * HOUR; }

/* The middle of the first cell holding 'mark' (the town's middle if none). */
static Vec2 place_of(const Tilemap *m, char mark)
{
    Vec2 p = vec2(TOWN_X + 15.0f * CELL, TOWN_Y + 7.5f * CELL);
    (void)tilemap_find(m, mark, &p);   /* leaves 'p' alone when there is no such mark */
    return p;
}

/* Where person 'i' stands at a place, from the place's middle: two rows of
 * three spots, so people who share a place stand side by side. Small
 * enough that a body stays inside a place's open cells. */
static Vec2 spot_offset(int i)
{
    const int row = i / 3;   /* whole rows of three: the division drops the remainder on purpose */
    return vec2((float)(i % 3 - 1) * CELL * 0.45f, (float)row * CELL * 0.4f - CELL * 0.2f);
}

/* Puts the goal on numbered spot 'index' (wrapping). */
static void set_goal(LabPeople2d *s, int index)
{
    s->goal_index = index % GOAL_COUNT;
    s->goal = place_of(&s->town, GOAL_MARKS[s->goal_index]);
    s->reached = false;
}

void lab_people2d_start(LabPeople2d *s, Uint64 seed)
{
    (void)seed;   /* the town's day is the same every time: no randomness */
    tilemap_from_text(&s->town, TOWN, TOWN_ROWS, CELL, vec2(TOWN_X, TOWN_Y));
    s->clock = START_HOUR * HOUR;
    s->day = 1;
    people2d_init(&s->people, day_length());
    People2dConfig cfg = people2d_config_default(CELL);
    cfg.half = CELL * 0.22f;
    cfg.speed = CELL * 2.5f;
    for (int i = 0; i < LAB_PEOPLE; i++) {
        People2dStop stops[LAB_STOPS];
        SDL_zeroa(stops);   /* the padding bytes too: the pool copies field by field anyway */
        for (int k = 0; k < LAB_STOPS; k++) {
            const LabStop *ls = &SCHEDULES[i][k];
            stops[k].place = vec2_add(place_of(&s->town, ls->mark), spot_offset(i));
            stops[k].arrive_by = ls->hour * HOUR;
            stops[k].stay = 0.0f;
            stops[k].facing = ls->facing;
            stops[k].face = true;
            stops[k].bark = ls->bark;
        }
        const int who = people2d_add(&s->people, stops[0].place, SCHEDULES[i][0].facing, &cfg);
        (void)people2d_set_schedule(&s->people, who, &s->town, stops, LAB_STOPS, s->clock);
        s->bark_id[i] = PEOPLE2D_NO_BARK;
    }
    s->player = s->prev_player = place_of(&s->town, 'P');
    s->player_heading = s->prev_player_heading = -S;
    set_goal(s, 0);
}

/* The goal moved by ALT (the next spot) or a click (any open cell). */
static void move_goal(LabPeople2d *s, const Input *in)
{
    if (input_pressed(in, ACTION_ALT)) set_goal(s, s->goal_index + 1);
    const Vec2 click = vec2(in->mouse_x, in->mouse_y);
    if (in->mouse_pressed[INPUT_MOUSE_LEFT] && !tilemap_box_blocked(&s->town, click, PLAYER_HALF)) {
        s->goal = click;
        s->goal_index = -1;
        s->reached = false;
    }
}

/* The diamond: MOVE walks it; FIRE held hands the push to the steer. */
static void move_player(LabPeople2d *s, const LabTick *t)
{
    const Input *in = t->in;
    s->prev_player = s->player;
    s->prev_player_heading = s->player_heading;
    s->auto_walk = input_down(in, ACTION_FIRE);
    s->steer = vec2(0.0f, 0.0f);
    Vec2 push = vec2(in->move_x, in->move_y);
    if (s->auto_walk) {
        const People2dSteer how = people2d_steer_default(PLAYER_HALF, CELL);
        push = people2d_steer_to(&how, &s->town, s->player, s->goal);
        s->steer = push;
        if (push.x == 0.0f && push.y == 0.0f && !s->reached) {
            s->reached = true;
            s->goals_reached++;
            lab_emit(t, EVT_LAB_PING, s->goals_reached, s->player.x);
        }
    }
    const float len = vec2_length(push);
    if (len > 1.0f) push = vec2_scale(push, 1.0f / len);
    if (len > 0.01f) {
        /* The diamond turns towards the way it walks, at a capped rate too. */
        const float want = SDL_atan2f(push.y, push.x);
        float d = SDL_fmodf(want - s->player_heading, 2.0f * SDL_PI_F);
        if (d > SDL_PI_F) d -= 2.0f * SDL_PI_F;
        if (d < -SDL_PI_F) d += 2.0f * SDL_PI_F;
        s->player_heading += clampf(d, -PLAYER_TURN * t->dt, PLAYER_TURN * t->dt);
    }
    s->player = tilemap_move(&s->town, s->player, PLAYER_HALF, vec2_scale(push, PLAYER_SPEED * t->dt));
}

void lab_people2d_update(LabPeople2d *s, const LabTick *t)
{
    s->clock += t->dt;
    if (s->clock >= day_length()) {
        s->clock -= day_length();
        s->day++;
    }
    people2d_tick(&s->people, &s->town, s->clock, t->dt);
    for (int i = 0; i < PEOPLE2D_MAX; i++) s->bark_left[i] = SDL_max(0.0f, s->bark_left[i] - t->dt);
    for (int e = 0; e < s->people.event_count; e++) {
        const People2dEvent *ev = &s->people.events[e];
        if (ev->kind == PEOPLE2D_EV_BLOCKED) s->blocked++;
        if (ev->kind != PEOPLE2D_EV_ARRIVED) continue;
        s->arrivals++;
        if (ev->bark >= 0 && ev->bark < BARK_COUNT) {
            s->bark_id[ev->person] = ev->bark;
            s->bark_left[ev->person] = BARK_TIME;
            lab_emit(t, EVT_LAB_PING, ev->person, ev->pos.x);
        }
    }
    move_goal(s, t->in);
    move_player(s, t);
}

/* ---- Drawing ---------------------------------------------------------------- */

/* The places' names, small and faint, just under their cells. */
static void draw_labels(const LabPeople2d *s, Renderer *r)
{
    for (int i = 0; i < PLACE_COUNT; i++) {
        const Vec2 p = place_of(&s->town, PLACES[i].mark);
        font_draw_text(r, PLACES[i].name, vec2(p.x, p.y + CELL * 0.45f), LABEL_SIZE, FONT_ALIGN_CENTER, LABEL);
    }
}

/* One person: the walk's corners as faint dashes, the body, the line it
 * faces along, and its bark above it while it lasts. */
static void draw_person(const LabPeople2d *s, Renderer *r, int i, float alpha)
{
    const Person2d *a = &s->people.items[i];
    const Color c = PEOPLE_COLORS[i % LAB_PEOPLE];
    const Vec2 at = people2d_pos_at(&s->people, i, alpha);
    const float heading = people2d_heading_at(&s->people, i, alpha);
    if (a->state == PEOPLE2D_WALKING) {
        Vec2 from = at;
        for (int k = a->path_next; k < a->path_len; k++) {
            neon_dashed_line(r, from, a->path[k], 1.5f, color_scale(c, 0.35f), 8.0f, 10.0f);
            from = a->path[k];
        }
    }
    const float radius = a->cfg.half * 1.25f;
    neon_ring(r, at, radius, 20, LINE_WIDTH, c);
    const Vec2 nose = vec2(SDL_cosf(heading), SDL_sinf(heading));
    neon_line(r, at, vec2_add(at, vec2_scale(nose, radius * 2.0f)), LINE_WIDTH, c);
    if (s->bark_left[i] > 0.0f && s->bark_id[i] >= 0) {
        const float fade = SDL_min(1.0f, s->bark_left[i] / 0.5f);
        font_draw_text(r, BARKS[s->bark_id[i]], vec2(at.x, at.y - radius - 30.0f), BARK_SIZE, FONT_ALIGN_CENTER,
                       color_with_alpha(BARK, fade));
    }
}

/* The goal (a ring with a cross, brighter once reached) and the diamond,
 * with the steer's push drawn out of it while FIRE walks it. */
static void draw_player(const LabPeople2d *s, Renderer *r, float alpha, float time)
{
    const float pulse = 1.0f + 0.15f * SDL_sinf(time * 5.0f);
    const Color g = color_scale(GOAL, s->reached ? 1.6f : 1.0f);
    neon_ring(r, s->goal, 20.0f * pulse, 24, LINE_WIDTH, g);
    neon_line(r, vec2(s->goal.x - 12.0f, s->goal.y), vec2(s->goal.x + 12.0f, s->goal.y), 2.0f, g);
    neon_line(r, vec2(s->goal.x, s->goal.y - 12.0f), vec2(s->goal.x, s->goal.y + 12.0f), 2.0f, g);
    const Vec2 at = vec2_lerp(s->prev_player, s->player, alpha);
    const float heading = s->prev_player_heading + (s->player_heading - s->prev_player_heading) * alpha;
    if (s->auto_walk && !s->reached) {   /* the steer's push, as a stick would show it */
        neon_line(r, at, vec2_add(at, vec2_scale(s->steer, PLAYER_HALF * 3.5f)), 2.0f, color_scale(GOAL, 0.8f));
    }
    neon_ngon(r, at, PLAYER_HALF * 1.4f, 4, heading, LINE_WIDTH, PLAYER);
    const Vec2 nose = vec2(SDL_cosf(heading), SDL_sinf(heading));
    neon_line(r, at, vec2_add(at, vec2_scale(nose, PLAYER_HALF * 2.2f)), LINE_WIDTH, PLAYER);
}

void lab_people2d_draw(const LabPeople2d *s, Renderer *r, float alpha, float time)
{
    tilemap_draw(&s->town, r, WALL_LINE, WALL_FILL, 2.0f);
    draw_labels(s, r);
    for (int i = 0; i < PEOPLE2D_MAX; i++) {
        if (s->people.items[i].active) draw_person(s, r, i, alpha);
    }
    draw_player(s, r, alpha, time);
    char text[64];   /* snprintf never writes past 'sizeof text' bytes */
    const int minutes = (int)(s->clock / HOUR * 60.0f);
    snprintf(text, sizeof text, "DAY %d  %02d:%02d", s->day, (minutes / 60) % 24, minutes % 60);
    font_draw_text(r, text, vec2(TOWN_X + 30.0f * CELL, TOWN_Y - 36.0f), 24.0f, FONT_ALIGN_RIGHT, PLAYER);
    snprintf(text, sizeof text, "GOALS REACHED %d", s->goals_reached);
    font_draw_text(r, text, vec2(TOWN_X, TOWN_Y - 36.0f), 24.0f, FONT_ALIGN_LEFT, GOAL);
    font_draw_text(r, "MOVE: WALK   HOLD FIRE: WALK TO THE GOAL   ALT OR CLICK: MOVE THE GOAL", vec2(960.0f, HELP_Y),
                   HELP_SIZE, FONT_ALIGN_CENTER, HELP);
}

void lab_people2d_bot(const LabPeople2d *s, Input *in, Uint64 tick)
{
    in->down[ACTION_FIRE] = true;                         /* the steer walks the diamond */
    in->down[ACTION_ALT] = s->reached && (tick % 30) < 2; /* a tap once there: the next goal */
}
