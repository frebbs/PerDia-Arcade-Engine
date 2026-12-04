/* =============================================================================
 * game/lab_gpu.c: the list of lab GPU releases (see lab_gpu.h)
 *
 * Two file-scope variables hold it all, for the whole run: g_releases, the
 * labs' release functions (a fixed array), and g_release_count, how many.
 * ============================================================================= */

#include "game/lab_gpu.h"

#include <SDL3/SDL.h>
#include "game/lab.h"   /* lab_leave */

static LabGpuRelease g_releases[LAB_GPU_MAX_RELEASES];
static int g_release_count;

bool lab_gpu_on_release(LabGpuRelease release)
{
    for (int i = 0; i < g_release_count; i++) {
        if (g_releases[i] == release) return true;   /* already on the list */
    }
    if (release == NULL || g_release_count >= LAB_GPU_MAX_RELEASES) {
        SDL_Log("labs: no room for another GPU release (LAB_GPU_MAX_RELEASES is %d)", LAB_GPU_MAX_RELEASES);
        return false;
    }
    g_releases[g_release_count++] = release;
    return true;
}

void labs_gpu_shutdown(struct SDL_GPUDevice *gpu)
{
    (void)gpu;
    lab_leave();   /* the open lab's non-GPU things (a job queue's threads): the program is ending */
    /* The last registered goes first, as a stack unwinds. */
    for (int i = g_release_count - 1; i >= 0; i--) g_releases[i]();
    g_release_count = 0;
}
