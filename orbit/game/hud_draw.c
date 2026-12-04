/* =============================================================================
 * game/hud_draw.c: the HUD (see hud.h)
 *
 * Drawing only reads the World. Things IN the world (the aim, the lock, a
 * bomber's arrow, the station's radio) are put on the screen through the
 * same rolling camera as the scene (view3r_project); the rest is placed by
 * anchors. Text uses the vector font's characters only.
 * ============================================================================= */

#include "game/hud.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/arms.h"
#include "game/flight.h"
#include "game/shapes.h"
#include "render/font.h"
#include "render/neon.h"
#include "ui/hud.h"
#include "ui/inventory.h"
#include "ui/radar.h"
#include "ui/reticle.h"
#include "ui/speech.h"

static const Color HUD_COLOR   = { 0.3f, 0.9f, 1.0f, 1.0f };
static const Color HUD_DIM     = { 0.3f, 0.6f, 0.8f, 0.8f };
static const Color HUD_WARN    = { 1.0f, 0.3f, 0.25f, 1.0f };
static const Color TITLE_COLOR = { 1.0f, 0.3f, 0.85f, 1.0f };
static const Color LOCK_COLOR  = { 1.0f, 0.25f, 0.2f, 1.0f };
static const Color SWARM_COLOR = { 1.0f, 0.2f, 0.5f, 1.0f };
static const Color CELL_COLOR  = { 0.4f, 1.0f, 0.8f, 1.0f };
static const Color RADIO_COLOR = { 0.7f, 1.0f, 0.75f, 1.0f };

static HudAnchor anchor(int value)
{
    return (HudAnchor)SDL_clamp(value, 0, HUD_ANCHOR_COUNT - 1);
}

/* Where the guns point, and the lock: brackets closing in as it holds,
 * red once locked, and the ring where to aim so a shot meets it. */
static void draw_aim(const World *w, Renderer *r, const View3R *v, float alpha)
{
    const Fighter *f = &w->fighter;
    if (!f->alive) return;
    const Vec3 pos = vec3_lerp(f->prev_pos, f->pos, alpha);
    const Basis3 b = flight_basis_at(f, alpha);
    Vec2 s;
    if (view3r_project(v, vec3_add(pos, vec3_scale(b.forward, tune.aim_distance)), &s, NULL)) {
        const float g = 14.0f;
        renderer_line(r, vec2(s.x - g * 2.0f, s.y), vec2(s.x - g * 0.6f, s.y), 2.0f, HUD_COLOR);
        renderer_line(r, vec2(s.x + g * 0.6f, s.y), vec2(s.x + g * 2.0f, s.y), 2.0f, HUD_COLOR);
        renderer_line(r, vec2(s.x, s.y + g * 0.6f), vec2(s.x, s.y + g * 1.4f), 2.0f, HUD_COLOR);
        renderer_glow(r, s, 3.0f, HUD_COLOR);
    }
    const Aim3Lock *lock = &w->lock;
    if (lock->target < 0 || !view3r_project(v, lock->at, &s, NULL)) return;
    /* The lock sight (ui/reticle.h) in this HUD's style: plain lines, no word. */
    const ReticleStyle style = {
        .seeking = color_scale(HUD_COLOR, 0.8f), .locked = LOCK_COLOR, .width = 2.5f, .arm = 0.45f,
        .lead = LOCK_COLOR, .lead_radius = 12.0f, .lead_width = 2.0f, .lead_segments = 16,
    };
    const float k = lock->locked ? 1.0f : reticle_progress(lock, tune.lock_time);
    reticle_brackets(r, s, lerpf(70.0f, 30.0f, k), lock->locked, &style);
    if (lock->locked && lock->solved) {
        Vec2 lead;
        if (view3r_project(v, reticle_lead_point(pos, lock->at, lock->aim), &lead, NULL)) reticle_lead(r, lead, &style);
    }
}

/* Bombers that are off the screen: an arrow on an ellipse round the middle,
 * pointing the way to turn. */
static void draw_bomber_arrows(const World *w, Renderer *r, const View3R *v, float alpha)
{
    const Vec2 mid = v->base.centre;
    for (int i = 0; i < FOE_MAX; i++) {
        const Foe *f = &w->foes[i];
        if (!f->active || f->kind != FOE_BOMBER) continue;
        const Vec3 p = vec3_lerp(f->prev_pos, f->pos, alpha);
        Vec2 s;
        if (view3r_project(v, p, &s, NULL) && s.x > 0.0f && s.y > 0.0f && s.x < (float)GAME_WIDTH && s.y < (float)GAME_HEIGHT) continue;
        const View3Point c = view3r_from_camera(v, p);
        const float a = SDL_atan2f(-c.up, c.right);   /* the screen's y grows downwards */
        const Vec2 dir = vec2(SDL_cosf(a), SDL_sinf(a));
        const Vec2 at = vec2(mid.x + dir.x * tune.arrow_ring_x, mid.y + dir.y * tune.arrow_ring_y);
        const Vec2 side = vec2(-dir.y, dir.x);
        const Vec2 tip = vec2_add(at, vec2_scale(dir, 22.0f));
        const Color c2 = shapes_foe_color(FOE_BOMBER);
        renderer_line(r, tip, vec2_add(at, vec2_scale(side, 12.0f)), 3.0f, c2);
        renderer_line(r, tip, vec2_sub(at, vec2_scale(side, 12.0f)), 3.0f, c2);
    }
}

/* The radar: the fighter at the middle, its nose up the screen. Each thing
 * is placed by where it is from the fighter IN THE FIGHTER'S OWN AXES
 * (basis3_to_local): across = right, up the radar = ahead; a stalk shows
 * how far above or below. */
static void draw_radar(const World *w, Renderer *r, float alpha)
{
    const Fighter *f = &w->fighter;
    const Vec2 c = hud_place(anchor(tune.hud_radar_anchor), tune.hud_margin + tune.radar_size, tune.hud_margin + tune.radar_size);
    /* The engine's radar (ui/radar.h) in this HUD's look. */
    const RadarStyle style = {
        .radius = tune.radar_size, .range = tune.radar_range,
        .back = { 0.0f, 0.05f, 0.1f, 0.6f }, .back_scale = 1.1f,
        .rim = HUD_DIM, .rim_width = 1.5f, .rim_segments = 40,
        .inner = color_scale(HUD_DIM, 0.5f), .inner_width = 1.0f, .inner_segments = 28,
        .stalk_width = 1.5f, .stalk_dim = 0.6f, .stalk_max = 0.5f,
        .marker = HUD_COLOR, .marker_width = 2.0f, .marker_nose = 9.0f, .marker_wing = 6.0f,
    };
    const Basis3 b = flight_basis_at(f, alpha);
    Radar radar;
    radar_begin(&radar, r, c, vec3_lerp(f->prev_pos, f->pos, alpha), &b, &style);
    /* The station's ring, as the fighter sees it. */
    for (int s = 0; s < 32; s++) {
        const float a0 = (float)s / 32.0f * 2.0f * SDL_PI_F, a1 = (float)(s + 1) / 32.0f * 2.0f * SDL_PI_F;
        radar_segment(&radar, r, vec3(tune.station_ring * SDL_cosf(a0), 0.0f, tune.station_ring * SDL_sinf(a0)),
                      vec3(tune.station_ring * SDL_cosf(a1), 0.0f, tune.station_ring * SDL_sinf(a1)), 1.5f, color_scale(HUD_COLOR, 0.5f));
    }
    /* The foes, then the pickups: a blip each (a local array, gone when the function returns). */
    HudBlip blips[FOE_MAX + PICKUP_MAX];
    int count = 0;
    for (int i = 0; i < FOE_MAX + PICKUP_MAX; i++) {
        const bool foe = i < FOE_MAX;
        if (foe ? !w->foes[i].active : !w->pickups[i - FOE_MAX].active) continue;
        blips[count++] = (HudBlip){ .pos = foe ? w->foes[i].pos : w->pickups[i - FOE_MAX].pos,
                                    .color = foe ? shapes_foe_color(w->foes[i].kind) : CELL_COLOR, .size = foe ? 7.0f : 5.0f };
    }
    radar_blips(&radar, r, blips, count, &style);
    radar_marker(&radar, r, &style);
}

/* A bar: the share filled in 'c', in a dim frame, 'w' x 'h' with its left
 * end at 'left' (the engine's hud_bar, ui/hud.h, with this HUD's style). */
static void bar(Renderer *r, Vec2 left, float w, float h, float share, Color c)
{
    const HudBarStyle style = { .fill = c, .fill_alpha = 0.75f, .frame = HUD_DIM, .frame_width = 1.5f };
    hud_bar(r, left, w, h, share, 0.0f, &style);
}

/* Shield, afterburner and speed, at their anchor; the cargo bay above them. */
static void draw_status(const World *w, Renderer *r)
{
    const Fighter *f = &w->fighter;
    const float size = hud_size(r, tune.hud_text_size, tune.hud_large_scale) * 0.8f, m = tune.hud_margin;
    const HudAnchor a = anchor(tune.hud_status_anchor);
    const float share = f->shield / SDL_max(1.0f, ship_def(w->ship)->shield);
    const bool low = share < 0.25f;
    hud_text(r, a, m, m, 0, "SHIELD", size, low ? HUD_WARN : HUD_DIM);
    const Vec2 at = hud_place(a, m + size * 6.5f, m + size * 0.5f);
    bar(r, at, 260.0f, size * 0.8f, share, low ? HUD_WARN : HUD_COLOR);
    hud_text(r, a, m, m, 2, "BOOST", size, HUD_DIM);
    bar(r, hud_place(a, m + size * 6.5f, m + size * 3.9f), 260.0f, size * 0.6f, f->boost, f->boosting ? (Color){ 1.0f, 0.6f, 0.2f, 1.0f } : HUD_DIM);
    char text[48];
    snprintf(text, sizeof text, "SPEED %d", (int)(vec3_length(f->vel) + 0.5f));
    hud_text(r, a, m, m, 4, text, size, HUD_DIM);
    /* The cargo bay: a slot per cell it can hold, a cell drawn in each one carried. */
    const InventoryBar bay = { a, m, m + size * 9.0f, tune.cargo_slot, 8.0f, tune.cargo_max };
    inventory_draw_slots(&w->cargo, &bay, r, color_scale(CELL_COLOR, 0.6f), 1.5f);
    for (int i = 0; i < w->cargo.count; i++) {
        const Vec2 c = inventory_slot_center(&bay, i);
        const float h = tune.cargo_slot * 0.32f;
        const Vec2 diamond[4] = { { 0.0f, -h }, { h * 0.6f, 0.0f }, { 0.0f, h }, { -h * 0.6f, 0.0f } };
        neon_poly(r, diamond, 4, c, 2.0f, CELL_COLOR);
    }
}

/* The rack: a line per weapon, the one in hand marked; rounds left, or a dash. */
static void draw_rack(const World *w, Renderer *r)
{
    const float size = hud_size(r, tune.hud_text_size, tune.hud_large_scale) * 0.8f, m = tune.hud_margin;
    const HudAnchor a = anchor(tune.hud_rack_anchor);
    char text[48];
    for (int k = 0; k < WEAPON_COUNT; k++) {
        const bool held = w->rack.selected == k, ready = rack_ready(&w->rack, k);
        if (k == WEAPON_PULSE) snprintf(text, sizeof text, "%s%d %s L%d", held ? "> " : "", k + 1, arms_name((WeaponId)k), w->rack.level[k]);
        else snprintf(text, sizeof text, "%s%d %s %d L%d", held ? "> " : "", k + 1, arms_name((WeaponId)k), w->rack.ammo[k], w->rack.level[k]);
        const Color c = held ? shapes_weapon_color((WeaponId)k) : ready ? HUD_DIM : color_scale(HUD_DIM, 0.4f);
        /* From a bottom anchor the lines count upwards (ui/hud.h): the pulse is kept on top either way. */
        const bool bottom = a == HUD_BOTTOM_LEFT || a == HUD_BOTTOM_CENTRE || a == HUD_BOTTOM_RIGHT;
        hud_text(r, a, m, m, (bottom ? WEAPON_COUNT - 1 - k : k) * 2, text, size, c);
    }
}

static float draw_top_strip(const World *w, Renderer *r)
{
    const float y = tune.hud_text_y, m = tune.hud_margin, size = hud_size(r, tune.hud_text_size, tune.hud_large_scale);
    renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, tune.hud_strip_height * 0.5f), (float)GAME_WIDTH, tune.hud_strip_height, (Color){ 0.0f, 0.0f, 0.0f, tune.hud_strip_alpha });
    char text[64];
    snprintf(text, sizeof text, "%07d", w->score);
    font_draw_text(r, text, vec2(m, y), size, FONT_ALIGN_LEFT, HUD_COLOR);
    if (w->combo.level > 1) {
        snprintf(text, sizeof text, "X%d", w->combo.level);
        font_draw_text(r, text, vec2(m + font_text_width("0000000", size) + size * 1.5f, y), size, FONT_ALIGN_LEFT, TITLE_COLOR);
    }
    snprintf(text, sizeof text, "HI %07d", SDL_max(w->hi_score, w->score));
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, y), size, FONT_ALIGN_CENTER, HUD_DIM);
    snprintf(text, sizeof text, "WAVE %d   LIVES %d", w->wave, w->lives);
    font_draw_text(r, text, vec2((float)GAME_WIDTH - m, y), size, FONT_ALIGN_RIGHT, HUD_COLOR);
    if (w->mode != MODE_CLASSIC && !w->demo) font_draw_text(r, game_mode_name(w->mode), vec2((float)GAME_WIDTH - m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_RIGHT, HUD_DIM);
    if (w->cheated && !w->demo) font_draw_text(r, "DEV", vec2(m, y + size * 1.6f), size * 0.7f, FONT_ALIGN_LEFT, (Color){ 1.0f, 0.55f, 0.1f, 1.0f });
    /* The swarm: how much of the ring it holds, against the share that loses it. */
    const float share = world_swarm_share(w), lose = tune.swarm_lose_share;
    const bool danger = share >= lose * 0.6f;
    const float bw = 420.0f, by = tune.hud_strip_height + size * 1.4f, left = (float)GAME_WIDTH * 0.5f - bw * 0.5f;
    bar(r, vec2(left, by), bw, size * 0.6f, share / lose, danger ? SWARM_COLOR : color_scale(SWARM_COLOR, 0.6f));
    snprintf(text, sizeof text, "SWARM ON THE RING %d%%", (int)(share * 100.0f + 0.5f));
    font_draw_text(r, text, vec2((float)GAME_WIDTH * 0.5f, by + size * 1.3f), size * 0.7f, FONT_ALIGN_CENTER, danger ? SWARM_COLOR : HUD_DIM);
    return by + size * 2.4f;
}

/* The station's words: over the hub when it is on the screen, else under the strip. */
static void draw_radio(const World *w, Renderer *r, const View3R *v, float below)
{
    if (!speech_active(&w->radio)) return;
    const float size = hud_size(r, tune.hud_text_size, tune.hud_large_scale) * 0.75f;
    Vec2 over = vec2((float)GAME_WIDTH * 0.5f, below + size * 3.0f);
    Vec2 s;
    if (view3r_project(v, vec3(0.0f, tune.hub_height, 0.0f), &s, NULL) && s.x > 300.0f && s.x < (float)GAME_WIDTH - 300.0f && s.y > below + size * 3.0f && s.y < (float)GAME_HEIGHT - 200.0f) over = s;
    speech_draw(&w->radio, r, over, size, RADIO_COLOR);
}

static void draw_messages(const World *w, Renderer *r)
{
    const float cx = (float)GAME_WIDTH * 0.5f, cy = (float)GAME_HEIGHT * 0.36f, big = tune.hud_message_size;
    char text[64];
    if (w->phase == PHASE_WAVE_INTRO) {
        snprintf(text, sizeof text, "WAVE %d", w->wave);
        font_draw_text(r, text, vec2(cx, cy - big), big, FONT_ALIGN_CENTER, TITLE_COLOR);
        font_draw_text(r, "GET READY", vec2(cx, cy + big * 0.4f), big * 0.4f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_WAVE_CLEAR) {
        font_draw_text(r, "WAVE CLEAR", vec2(cx, cy - big * 0.5f), big * 0.8f, FONT_ALIGN_CENTER, HUD_COLOR);
    } else if (w->phase == PHASE_GAME_OVER) {
        font_draw_text(r, "GAME OVER", vec2(cx, cy - big * 0.5f), big, FONT_ALIGN_CENTER, TITLE_COLOR);
        if (world_swarm_share(w) >= tune.swarm_lose_share) font_draw_text(r, "THE SWARM HAS TAKEN THE RING", vec2(cx, cy + big * 0.35f), big * 0.35f, FONT_ALIGN_CENTER, SWARM_COLOR);
        if (w->phase_time >= tune.game_over_input_delay) font_draw_text(r, "FIRE: PLAY AGAIN   ESC: TITLE", vec2(cx, cy + big * 0.9f), big * 0.35f, FONT_ALIGN_CENTER, HUD_DIM);
    }
    const Fighter *f = &w->fighter;
    const float size = hud_size(r, tune.hud_text_size, tune.hud_large_scale);
    if (f->alive && f->outside) font_draw_text(r, "RETURN TO THE STATION", vec2(cx, (float)GAME_HEIGHT * 0.62f), size, FONT_ALIGN_CENTER, HUD_WARN);
    else if (f->alive && w->cargo.count > 0) font_draw_text(r, "CELLS ON BOARD: FLY THROUGH THE DOCK", vec2(cx, (float)GAME_HEIGHT * 0.62f), size * 0.7f, FONT_ALIGN_CENTER, CELL_COLOR);
}

/* The cockpit's frame: struts at the corners, as from inside the canopy. */
static void draw_canopy(const World *w, Renderer *r)
{
    if (!w->cockpit || !w->fighter.alive) return;
    const Color c = color_scale(shapes_fighter_palette(w->ship)[1], 0.5f);
    const float W = (float)GAME_WIDTH, H = (float)GAME_HEIGHT;
    renderer_line(r, vec2(0.0f, H * 0.78f), vec2(W * 0.22f, H), 4.0f, c);
    renderer_line(r, vec2(W, H * 0.78f), vec2(W * 0.78f, H), 4.0f, c);
    renderer_line(r, vec2(W * 0.3f, 0.0f), vec2(0.0f, H * 0.3f), 3.0f, color_scale(c, 0.6f));
    renderer_line(r, vec2(W * 0.7f, 0.0f), vec2(W, H * 0.3f), 3.0f, color_scale(c, 0.6f));
}

void hud_draw(const World *w, Renderer *r, const View3R *v, float alpha)
{
    const Fighter *f = &w->fighter;
    if (f->hit_flash > 0.0f && !r->style.reduce_flashing) {   /* a red wash when hit */
        renderer_rect(r, vec2((float)GAME_WIDTH * 0.5f, (float)GAME_HEIGHT * 0.5f), (float)GAME_WIDTH, (float)GAME_HEIGHT, (Color){ 1.0f, 0.1f, 0.1f, 0.12f * f->hit_flash / 0.25f });
    }
    draw_canopy(w, r);
    draw_aim(w, r, v, alpha);
    draw_bomber_arrows(w, r, v, alpha);
    const float below = draw_top_strip(w, r);
    draw_radar(w, r, alpha);
    draw_status(w, r);
    draw_rack(w, r);
    draw_radio(w, r, v, below);
    draw_messages(w, r);
}
