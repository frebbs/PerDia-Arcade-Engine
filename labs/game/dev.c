/* =============================================================================
 * game/dev.c: the labs' Debug-build scene variable (the engine's
 * GAME_DEV_SCENE hook, named in game/game_info.h)
 *
 *   PERDIA_LAB=<name>   opens that lab (its name in game/labs.def: hello...)
 *                     and PINS it: the demo stays on it. With the bot and
 *                     a snapshot it shows one lab:
 *       PERDIA_SCENE=bot PERDIA_LAB=hello PERDIA_SNAP=/tmp/shot PERDIA_SNAP_AT=2,6 ./perdia_labs
 *   PERDIA_LAB=list     opens the lab list over the first lab
 * An unknown name prints the names there are. The engine calls the hook
 * only when PERDIA_SCENE is set, before (stage 0) and after (stage 1) its own
 * variables; the labs act at stage 1, once the World has been started.
 * ============================================================================= */
#include "game/world.h"

#include <SDL3/SDL.h>

void labs_dev_scene(World *w, int stage)
{
    if (stage != 1) return;
    const char *name = SDL_getenv("PERDIA_LAB");   /* borrowed: owned by the environment */
    if (name == NULL) return;
    if (SDL_strcmp(name, "list") == 0) {
        w->list_open = true;
        w->list_cursor = (int)w->lab;
        w->lab_pinned = true;   /* the demo leaves the list open */
        return;
    }
    const LabId id = lab_find(name);
    if (id == LAB_COUNT) {
        SDL_Log("PERDIA_LAB=%s: no such lab. The labs:", name);
        for (int i = 0; i < LAB_COUNT; i++) SDL_Log("  %s", lab_info(i)->name);
        return;
    }
    world_open_lab(w, id);
    w->lab_pinned = true;
}
