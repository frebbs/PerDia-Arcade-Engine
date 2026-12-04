/* =============================================================================
 * game/lab_jobs.h: the JOBS lab (core/jobs.h, the job queue)
 *
 * What it shows: work split into jobs on worker threads, and a world that
 * stays the same whatever number of threads ran it. Each tick a field of
 * 32 rows (two moving ripples that cross) is split into one job a row; the
 * lab adds the 32 jobs, waits for them (jobs_wait), then takes the rows in
 * SLOT order and folds them into a hash. FIRE cycles the workers 0 / 2 / 4
 * / 8, making the queue again; the field and its hash do not change, while
 * the count of jobs each worker happened to run (drawn under the field)
 * changes from tick to tick. labs.labs plays and replays the lab, FIRE and
 * all, and compares the two states byte for byte.
 *
 * The queue itself is NOT in the state: it holds threads and semaphores
 * (pointers the lab owns), and the state owns no pointer and is compared
 * byte for byte. It is a file-scope static of lab_jobs.c, made by the
 * first update, and shut down when the lab is left (lab_on_leave,
 * game/lab.h): another lab opened, this one started again, or the end of
 * the program.
 * ============================================================================= */
#pragma once

#include <stdbool.h>
#include <SDL3/SDL_stdinc.h>
#include "input/input.h"
#include "render/renderer.h"
#include "game/lab_tick.h"

/* The field's size, in cells. */
enum { LAB_JOBS_ROWS = 32, LAB_JOBS_COLS = 48 };

typedef struct LabJobs {
    int    choice;    /* which of the worker counts (0, 2, 4, 8) FIRE has picked */
    int    workers;   /* that count */
    int    jobs;      /* jobs run in the last tick */
    int    presses;   /* how many times FIRE changed the workers */
    Uint32 hash;      /* the field's rows, taken in slot order, hashed (the same for any worker count) */
    Uint8  cells[LAB_JOBS_ROWS][LAB_JOBS_COLS];   /* each cell's brightness, 0..255 */
} LabJobs;

/* Starts the lab: no workers yet (the first update makes the queue). */
void lab_jobs_start(LabJobs *s, Uint64 seed);

/* One tick: FIRE picks the next worker count; the field is built in row
 * jobs, waited for and taken in slot order. */
void lab_jobs_update(LabJobs *s, const LabTick *t);

/* The field as cells, the workers and jobs a tick, and the jobs each
 * worker ran last tick. */
void lab_jobs_draw(const LabJobs *s, Renderer *r, float alpha, float time);

/* Taps FIRE every two seconds: every worker count in ten seconds. */
void lab_jobs_bot(const LabJobs *s, Input *in, Uint64 tick);
