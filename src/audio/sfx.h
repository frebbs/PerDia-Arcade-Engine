/* =============================================================================
 * audio/sfx.h: sound effect IDs and the built-in retro synthesiser
 *
 * Instead of loading recorded sound files, every effect is GENERATED when the
 * game starts, from a handful of numbers: a waveform, a pitch sweep, a volume
 * envelope and a filter. That's how early-80s arcade sound chips worked, and
 * it's the idea behind tools like "sfxr". It suits the neon-retro look, needs
 * no asset files, and a sound is easy to tweak by changing a number.
 *
 * This file has no SDL audio calls, so the game rules (which only need the
 * SfxId names) and the tests can include it without opening a sound device.
 *
 * Pattern: the engine's own sounds plus the game's (an X-macro list,
 * game/sfx.def, expanded three times: here into SfxId, in sfx.c into the
 * designs and the names). The functions are pure functions of their
 * arguments over const tables, except that sfx_generate allocates the
 * buffer it hands back. audio_init calls it once per sound at start-up;
 * tools/sfx_dump.c writes every sound to a WAV file. sfx_render fills a
 * buffer the caller already has instead (a lab drawing a sound's shape).
 *
 * Example (from tools/sfx_dump.c):
 *     float *samples = NULL;   // OWNED once generated: freed below
 *     int count = 0;
 *     if (!sfx_generate((SfxId)id, rate, &samples, &count)) continue;
 *     SDL_snprintf(path, sizeof path, "%s/%s.wav", argv[1], sfx_name((SfxId)id));
 *     write_wav(path, samples, count, rate);
 *     SDL_free(samples);
 * ============================================================================= */
#pragma once

#include <stdbool.h>

/* One entry per sound the game can play. */
typedef enum SfxId {
    SFX_ENEMY_EXPLODE,
    SFX_PLAYER_EXPLODE,
    SFX_WAVE_START,
    SFX_WAVE_CLEAR,
    SFX_MENU_MOVE,        /* menu selection moved / value changed */
    SFX_MENU_SELECT,      /* menu item confirmed */
    SFX_ACHIEVEMENT,      /* jingle for an unlocked achievement */
    SFX_BLAST,            /* a deep blast: a bloom bursts, an Elite or a mine goes */
    SFX_BOSS_ALARM,       /* a boss arrives / gets angrier: a two-tone siren */
    /* M9 power-ups */
    SFX_PICKUP_DROP,      /* a capsule dropped: a soft two-note chime */
    SFX_POWERUP,          /* a capsule caught: a fast rising sparkle */
    SFX_POWER_DOWN,       /* a power-up weapon ran out: two falling notes */
    SFX_SPECIAL_USE,      /* a special switched on: a rising whoosh with a chime */
    SFX_SMART_BOMB,       /* the smart bomb: a huge deep boom */
    SFX_SHIELD_BREAK,     /* the shield popped: a glassy crack */
    SFX_DENIED,           /* can't use that now: a short low buzz */
    /* M9 stage 3: bonuses */
    SFX_COMBO_UP,         /* the combo multiplier went up: a quick bright blip pair */
    SFX_EXTRA_LIFE,       /* an extra life: a longer triumphant arpeggio */
    SFX_MEDAL,            /* a medal caught: a sparkly ping */
    SFX_SHOT,             /* the player's shot: a short glassy "pew" */
    SFX_POP,              /* an enemy shot: a bright rising pop */
    /* The screens round the game (0.58): going back, and the pause menu
     * opening and closing. A game's sound set (GAME_SFX_SET) may give each
     * its own file; the synth's versions sound as the screens did before. */
    SFX_MENU_BACK,        /* leaving a screen: BACK, Esc, its BACK row */
    SFX_PAUSE_OPEN,       /* the pause menu opens */
    SFX_PAUSE_CLOSE,      /* the pause menu closes and play goes on */
    /* The GAME's own sounds follow (optional: game/sfx.def). Each line
     *
     *     GAME_SFX(LASER, "laser", { .layer_count = 1, .layers = { { WAVE_SQUARE, 900.0f, 200.0f, ... } } })
     *
     * becomes SFX_LASER here, a name for tools ("laser"), and its design:
     * an SfxDef written out as data (audio/sfx_internal.h says what the
     * numbers are). A line GAME_SFX_IMPORTANT(LASER) marks one that must
     * never be dropped when many sounds play at once. */
#define GAME_SFX(id, name, ...) SFX_##id,
#define GAME_SFX_IMPORTANT(id)
#include "game/sfx.def"
#undef GAME_SFX
#undef GAME_SFX_IMPORTANT
    SFX_COUNT
} SfxId;

/* Generates sound 'id' as mono float samples (-1..1) at 'sample_rate'.
 *
 * On success, '*out_samples' points to a NEW HEAP BUFFER of '*out_count'
 * floats, and the CALLER OWNS it: it must be released with SDL_free().
 * Returns false (and sets nothing) if memory runs out or the sound's
 * design has no length.
 *
 * 'float **out_samples' is a pointer to the caller's pointer variable. The
 * function needs that extra level so it can make the caller's pointer point
 * at the buffer it allocates. */
bool sfx_generate(SfxId id, int sample_rate, float **out_samples, int *out_count);

/* How many samples sound 'id' lasts at 'sample_rate': until its last layer
 * ends (a layer's delay plus its duration). 0 for a design with no length. */
int sfx_length(SfxId id, int sample_rate);

/* Renders sound 'id' at 'sample_rate' into the caller's buffer 'out', which
 * holds 'capacity' floats: the same samples sfx_generate makes, cut short
 * if the buffer is (the first samples are the same whatever 'capacity' is).
 * Returns how many it wrote: sfx_length, or 'capacity' if that is less.
 * Allocates nothing; 'out' stays the caller's. */
int sfx_render(SfxId id, int sample_rate, float *out, int capacity);

/* A short lowercase name for each sound ("shot", "enemy_explode"...; the
 * game's from its list), used for file names of the generated sample sets
 * (assets/sfx/<set>/<name>.wav). "unknown" for a bad or unnamed id. The
 * string is static: never free it. */
const char *sfx_name(SfxId id);

/* M14: sounds the player must hear even when the mixer is full (the smart
 * bomb, the ship blowing up, an extra life, an achievement): the mixer
 * steals other voices first. A game adds its own with GAME_SFX_IMPORTANT
 * lines in game/sfx.def. */
bool sfx_important(SfxId id);
