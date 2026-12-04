/* =============================================================================
 * game/ship.c: the fighter table, how each is earned, and how each is drawn
 * on the launch screen (see ship.h)
 * ============================================================================= */

#include "game/ship.h"

#include <stdio.h>   /* snprintf */
#include <SDL3/SDL.h>
#include "core/config.h"
#include "core/tuning.h"
#include "game/game_info.h"   /* orbit_launch_lines: the launch screen's line */
#include "game/shapes.h"
#include "render3d/mesh3d_oriented.h"

/* Names, texts, pictures and colours: design, so they stay in code. Not
 * 'const': SHIPS_row() writes the tuned numbers into the row it hands out. */
static ShipDef SHIPS[SHIP_COUNT] = {
    [SHIP_BALANCED] = {
        .name = "THE LANCER", .about = "BALANCED. A GOOD FIRST FIGHTER", .unlock_text = "",
        .art = ART_SHIP_A, .color = { 0.3f, 0.95f, 1.0f, 1.0f },
    },
    [SHIP_FAST] = {
        .name = "THE WASP", .about = "QUICK TO TURN. A LIGHT SHIELD", .unlock_text = "REACH WAVE 4 TO UNLOCK",   /* the wave is tune.ship_unlock_wave: keep the two in step */
        .art = ART_SHIP_B, .color = { 0.55f, 1.0f, 0.45f, 1.0f },
    },
    [SHIP_HEAVY] = {
        .name = "THE BASTION", .about = "SLOW. A HEAVY SHIELD AND SEEKERS", .unlock_text = "DOCK CELLS 10 TIMES OVER ANY GAMES",   /* the achievement dock_master (data/achievements.txt) */
        .art = ART_SHIP_C, .color = { 1.0f, 0.65f, 0.25f, 1.0f },
    },
};

/* A row with its numbers filled in from the tuning file, so the code never
 * reads a stale copy (F7 reloads the file while playing). */
static const ShipDef *SHIPS_row(int i)
{
    ShipDef *p = &SHIPS[i];
    p->thrust     = tune.craft_thrust[i];
    p->top_speed  = tune.craft_top_speed[i];
    p->turn       = tune.craft_turn[i];
    p->shield     = tune.craft_shield[i];
    p->radius     = tune.craft_radius[i];
    p->draw_scale = tune.craft_draw_scale[i];
    p->seekers    = tune.craft_seekers[i];
    return p;
}

const ShipDef *ship_def(ShipType type)
{
    return SHIPS_row((type >= 0 && type < SHIP_COUNT) ? (int)type : (int)SHIP_BALANCED);
}

bool ship_unlocked_by(ShipType type, const GameEvent *e)
{
    if (e->cheated) return false;
    return type == SHIP_FAST && e->type == EVT_WAVE_STARTED && e->wave >= tune.ship_unlock_wave;
}

const char *orbit_ship_achievement(int ship)
{
    return ship == SHIP_HEAVY ? "dock_master" : NULL;
}

int orbit_launch_lines(int ship, char lines[][LAUNCH_LINE_LEN], int max)
{
    if (max < 1) return 0;
    const ShipDef *def = ship_def((ShipType)ship);
    snprintf(lines[0], LAUNCH_LINE_LEN, "TOP SPEED %d   SHIELD %d   TURN %d%%", (int)def->top_speed, (int)def->shield, (int)(def->turn * 100.0f + 0.5f));
    return 1;
}

void ship_draw(Renderer *r, const Art *art, ShipType type, Vec2 pos, float height, float tilt, float lit)
{
    const ShipDef *def = ship_def(type);
    const Texture *tex = art_get(art, def->art);
    if (tex != NULL) {
        const Color white = { 1.0f, 1.0f, 1.0f, 1.0f };
        renderer_sprite(r, tex, pos, height * (float)tex->width / (float)tex->height, height, 0.0f, color_scale(white, lit));
        return;
    }
    /* Its mesh, from a camera of its own whose middle is 'pos': above and
     * behind, the fighter turned three quarters towards the viewer. */
    View3 v;
    const float depth = 9.0f;
    view3_init(&v, vec3(0.0f, depth * 0.35f, -depth), 0.0f, 0.35f, 0.6f, vec2((float)GAME_WIDTH, (float)GAME_HEIGHT), pos, 0.5f);
    const float scale = height * 2.4f * depth / (v.focal * 5.0f);   /* the mesh is about 5 units long */
    const Basis3 b = basis3_from_yaw_pitch_roll(2.4f + tilt * 0.5f, -0.1f, tilt * 0.4f);
    static const Vec3 LIGHT = { 0.5f, 0.8f, -0.3f };
    const Mesh3OrientedStyle style = {
        .base = { .palette = shapes_fighter_palette(type), .line_width = 2.5f, .brightness = lit, .light = &LIGHT, .ambient = 0.4f },
    };
    mesh3_draw_oriented(r, &v, shapes_fighter(type), vec3(0.0f, 0.0f, 0.0f), scale, &b, &style);
}
