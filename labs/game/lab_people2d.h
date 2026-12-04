/* =============================================================================
 * game/lab_people2d.h: the PEOPLE2D lab, a small town that keeps its day
 *
 * What it shows: systems/people2d.h. A town of houses, a chapel, a market,
 * a tavern and a field, seen from above (a Tilemap). Six people keep their
 * schedules on a fast clock (a day in 144 seconds, shown at the top): each
 * sets off in time to be at the next place by its hour, walks round the
 * walls, turns at a capped rate (the line from each body is where it
 * faces), and on arrival says its bark, shown as a short line above it.
 * The faint dashes are each walk's planned corners.
 *
 * The player (the diamond) walks with MOVE (WASD). Holding FIRE hands the
 * walking to people2d_steer_to: the diamond walks itself to the GOAL (the
 * ring with a cross) through the streets. ALT moves the goal to the next
 * numbered spot; a click puts it on any open cell. The bot holds FIRE and
 * moves the goal each time it is reached.
 *
 * The state is fixed-size and owns no pointer (game/lab.h): the town, the
 * pool of people and the clock are all inside it.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "physics/tilemap.h"
#include "render/renderer.h"
#include "systems/people2d.h"
#include "game/lab_tick.h"

typedef struct LabPeople2d {
    Tilemap  town;                       /* the streets and houses */
    People2d people;                     /* the six people and their schedules */
    float    clock;                      /* the time of day, seconds (0..the day's length) */
    int      day;                        /* days begun, from 1 */
    Vec2     player, prev_player;        /* the diamond's middle (prev_: last tick's) */
    float    player_heading, prev_player_heading;
    Vec2     goal;                       /* where FIRE walks the diamond */
    Vec2     steer;                      /* the steer's push this tick ((0, 0) when FIRE is not held) */
    int      goal_index;                 /* which numbered spot it is on (-1: clicked) */
    int      goals_reached;              /* how many times the diamond got there (the tests read it) */
    int      arrivals;                   /* ARRIVED events so far (the tests read it) */
    int      blocked;                    /* BLOCKED events so far: 0, as every stop has room (the tests read it) */
    int      bark_id[PEOPLE2D_MAX];      /* each person's last bark line */
    float    bark_left[PEOPLE2D_MAX];    /* seconds it stays on screen */
    bool     auto_walk;                  /* FIRE held this tick: the steer walks */
    bool     reached;                    /* the diamond is at the goal */
} LabPeople2d;

/* Builds the town, puts the six people at home on their schedules, the
 * clock at six in the morning, the diamond in the market square. */
void lab_people2d_start(LabPeople2d *s, Uint64 seed);

/* One tick: the clock runs, the people keep their day, the diamond walks
 * (by MOVE, or by the steer while FIRE is held); ALT or a click moves the goal. */
void lab_people2d_update(LabPeople2d *s, const LabTick *t);

/* The town, the places' names, the people with their facing, paths and
 * barks, the goal, the diamond, the clock and a line of help. */
void lab_people2d_draw(const LabPeople2d *s, Renderer *r, float alpha, float time);

/* Holds FIRE (the steer walks the diamond) and taps ALT once the goal is reached. */
void lab_people2d_bot(const LabPeople2d *s, Input *in, Uint64 tick);
