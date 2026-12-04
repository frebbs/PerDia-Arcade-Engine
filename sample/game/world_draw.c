/* =============================================================================
 * game/world_draw.c: drawing the sample game's field and its HUD
 *
 * Drawing only READS the World ('const World *'): nothing here can change
 * the game, so a frame may be drawn any number of times between two ticks.
 * 'alpha' (0..1) says how far we are between the last tick and the next:
 * everything that moves is drawn at prev_pos + (pos - prev_pos) * alpha, so
 * motion is smooth at any frame rate.
 *
 * Every thing has a sprite OR a vector shape: art_get returns NULL when the
 * image is missing (the sample ships none) or GRAPHICS is set to VECTOR.
 * ============================================================================= */

#include "game/world.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/backdrop.h"
#include "render/font.h"
#include "render/neon.h"
#include "ui/hud.h"   /* hud_size: bigger with Settings > Accessibility > HUD SIZE */

static const Color SHOT_COLOR  = { 0.3f, 0.95f, 1.0f, 1.0f };
static const Color POD_COLOR   = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color ZONE_COLOR  = { 0.3f, 0.6f, 0.8f, 0.25f };
static const Color HUD_COLOR   = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HUD_DIM     = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color TITLE_COLOR = { 1.0f, 0.3f, 0.85f, 1.0f };

static void draw_pods(const World *w, Renderer *r, const Art *art, float alpha)
{
    const Texture *tex = art_get(art, ART_POD);
    const float half = tune.pod_size * 0.5f;
    /* The vector pod: a diamond. Points around (0, 0); neon_poly joins the last to the first. */
    const Vec2 shape[4] = { { 0, -half }, { half * 0.8f, 0 }, { 0, half }, { -half * 0.8f, 0 } };
    for (int i = 0; i < POD_MAX; i++) {
        const Pod *pod = &w->pods[i];
        if (!pod->active) continue;
        Vec2 pos = vec2_lerp(pod->prev_pos, pod->pos, alpha);
        if (tex != NULL) {
            renderer_sprite(r, tex, pos, tune.pod_size, tune.pod_size, 0.0f, (Color){ 1.0f, 1.0f, 1.0f, 1.0f });
            continue;
        }
        float pulse = 0.85f + 0.15f * SDL_sinf(w->time * 5.0f + pod->sway_phase);
        renderer_glow(r, pos, half * 0.9f, color_with_alpha(POD_COLOR, 0.35f * pulse));
        neon_poly(r, shape, 4, pos, tune.vector_line_width, color_scale(POD_COLOR, pulse));
    }
}

static void draw_player(const World *w, Renderer *r, const Art *art, float alpha)
{
    /* Shots first (under the craft): short bright streaks trailing below each shot. */
    for (int i = 0; i < SHOT_MAX; i++) {
        const Shot *s = &w->shots[i];
        if (!s->active) continue;
        Vec2 pos = vec2_lerp(s->prev_pos, s->pos, alpha);
        neon_line(r, pos, vec2(pos.x, pos.y + tune.shot_length), tune.shot_width, color_scale(SHOT_COLOR, tune.shot_brightness));
    }
    const Player *p = &w->player;
    if (!p->alive) return;
    /* Invulnerable after a respawn: it blinks (a steady dim glow with
     * Reduce Flashing on). */
    float lit = 1.0f;
    if (p->invuln > 0.0f) {
        lit = r->style.reduce_flashing ? 0.5f : (SDL_fmodf(p->invuln, tune.player_blink_period) < tune.player_blink_period * 0.5f ? 0.25f : 1.0f);
    }
    /* The craft chosen on the launch screen: its sprite or its vector hull (game/ship.c). */
    ship_draw(r, art, w->ship, vec2_lerp(p->prev_pos, p->pos, alpha), tune.player_size * tune.player_draw_scale, p->tilt, lit);
}

/* A thin translucent strip along the top: score, hi-score, wave and lives. */
static void draw_top_strip(const World *w, Renderer *r)
{
    const float y = tune.hud_text_y, m = tune.hud_margin;
    const float size = hud_size(r, tune.hud_text_size, tune.hud_large_scale);
    renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, tune.hud_strip_height * 0.5f), (float)GAME_WIDTH,
                  tune.hud_strip_height, (Color){ 0.0f, 0.0f, 0.0f, tune.hud_strip_alpha });

    /* 'text' is a local array: snprintf never writes past 'sizeof text' bytes. */
    char text[64];
    snprintf(text, sizeof text, "%07d", w->score);
    font_draw_text(r, text, vec2(m, y), size, FONT_ALIGN_LEFT, HUD_COLOR);
    if (w->combo.level > 1) {   /* the combo, beside the score */
        snprintf(text, sizeof text, "X%d", w->combo.level);
        font_draw_text(r, text, vec2(m + font_text_width("0000000", size) + size * 1.5f, y), size, FONT_ALIGN_LEFT, TITLE_COLOR);
    }
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, y), size, FONT_ALIGN_CENTER, HUD_DIM);
    snprintf(text, sizeof text, "WAVE %d   LIVES %d", w->wave, w->lives);
    font_draw_text(r, text, vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD_COLOR);

    if (w->mode != MODE_CLASSIC && !w->demo) {   /* under WAVE / LIVES: the mode, where it isn't the plain one */
        font_draw_text(r, game_mode_name(w->mode), vec2((float)GAME_WIDTH - m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_RIGHT, HUD_DIM);
    }
    if (w->cheated && !w->demo) {   /* a cheated run says so */
        font_draw_text(r, "DEV", vec2(m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_LEFT, (Color){ 1.0f, 0.55f, 0.1f, 1.0f });
    }
}

/* The big words in the middle: WAVE n, WAVE CLEAR, GAME OVER. */
static void draw_messages(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.5f, big = tune.hud_message_size;
    char text[64];
    if (w->phase == PHASE_WAVE_INTRO) {
        snprintf(text, sizeof text, "WAVE %d", w->wave);
        font_draw_text(r, text, vec2(cx, cy - big), big, FONT_ALIGN_CENTER, TITLE_COLOR);
        font_draw_text(r, "GET READY", vec2(cx, cy + big * 0.4f), big * 0.4f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "WAVE CLEAR", vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_GAME_OVER) {
        font_draw_text(r, "GAME OVER", vec2(cx, cy - big * 0.5f), big, FONT_ALIGN_CENTER, TITLE_COLOR);
        if (w->phase_time >= tune.game_over_input_delay) {
            font_draw_text(r, "FIRE: PLAY AGAIN   ESC: TITLE", vec2(cx, cy + big * 0.9f), big * 0.35f, FONT_ALIGN_CENTER, HUD_DIM);
        }
    }
}

void world_draw(const World *w, Renderer *r, const Art *art, Uint64 ui_tick, float alpha)
{
    backdrop_draw(r, art, ui_tick, alpha, tune.backdrop_field_strength, NULL);

    /* Screen shake (render/shake.h): trauma squared, scaled by the accessibility setting. */
    renderer_set_offset(r, shake_offset(&w->shake, tune.shake_max, w->shake_strength, w->time));
    /* A faint line: the ship can't fly higher than this. */
    const float zone_y = (float)GAME_HEIGHT - tune.player_zone_height - tune.player_size * 0.5f;
    renderer_line(r, vec2(0.0f, zone_y), vec2((float)GAME_WIDTH, zone_y), tune.vector_line_width * 0.5f, ZONE_COLOR);
    draw_pods(w, r, art, alpha);
    draw_player(w, r, art, alpha);
    particles_draw(&w->particles, r, alpha, art_dot(art));
    renderer_set_offset(r, vec2(0.0f, 0.0f));   /* the HUD never shakes */
    draw_top_strip(w, r);
    draw_messages(w, r);
}
