/* =============================================================================
 * render/renderer_capture.c: a second copy of the frame, read back from the GPU
 *
 * The frame capture declared in render/renderer.h (renderer_capture_enable,
 * _map, _unmap, _format), for stills and recordings (core/snap.h, core/host.h).
 * After renderer_capture_enable, every renderer_end_frame also draws the
 * finished picture into a 1920 x 1080 texture, with the interface layers the
 * capture was asked for (render/layer.h: none unless set), and copies it into
 * a download buffer the CPU can read once the GPU has finished.
 *
 * Ownership: the texture, the buffer and the fence are the Renderer's
 * (released by renderer_shutdown). The mapped pixels are BORROWED until
 * renderer_capture_unmap.
 * ============================================================================= */

#include "render/renderer.h"

#include "core/config.h"
#include "render/gpu_ledger.h"   /* gpu_create_... / gpu_release_...: every GPU object counted */
#include "render/layer.h"

bool renderer_capture_enable(Renderer *r)
{
    if (renderer_capture_format(r) == NULL) {
        SDL_Log("Capture: the window's pixel format (%d) isn't 8 bits per channel", (int)r->output_format);
        return false;
    }
    if (r->capture_texture != NULL) return true;   /* on already: a second pair would lose (leak) the first */
    SDL_GPUTextureCreateInfo tex_info = {
        .type                 = SDL_GPU_TEXTURETYPE_2D,
        .format               = r->output_format,   /* the composite pipeline writes this format */
        .usage                = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
        .width                = (Uint32)GAME_WIDTH,
        .height               = (Uint32)GAME_HEIGHT,
        .layer_count_or_depth = 1,
        .num_levels           = 1,
    };
    r->capture_texture = gpu_create_texture(r->gpu, &tex_info, "renderer.capture");
    /* 4 bytes per pixel. The (Uint32) casts happen BEFORE multiplying, so the
     * product is computed in 32 bits (about 8 MB, far below the limit). */
    SDL_GPUTransferBufferCreateInfo buf_info = {
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD,
        .size  = (Uint32)GAME_WIDTH * (Uint32)GAME_HEIGHT * 4u,
    };
    r->capture_buffer = gpu_create_transfer(r->gpu, &buf_info, "renderer.capture");
    if (r->capture_texture == NULL || r->capture_buffer == NULL) {
        SDL_Log("Capture: creating the texture / buffer failed: %s", SDL_GetError());
        /* Both or neither: a texture left set alone would make every later
         * frame copy into a buffer that is not there (both releases are safe on NULL). */
        gpu_release_texture(r->gpu, r->capture_texture);
        gpu_release_transfer(r->gpu, r->capture_buffer);
        r->capture_texture = NULL;
        r->capture_buffer  = NULL;
        return false;
    }
    return true;
}

/* The end of a captured frame: composite once more into the 1920x1080
 * texture, copy that into the download buffer, and submit with a FENCE: a
 * GPU-side flag that renderer_capture_map waits on before reading. */
void renderer_capture_record(Renderer *r)
{
    SDL_GPUViewport full = { 0.0f, 0.0f, (float)GAME_WIDTH, (float)GAME_HEIGHT, 0.0f, 1.0f };
    postfx_composite(&r->postfx, r->cmd, r->capture_texture, &full);
    /* The interface layers the capture was asked to take (render/layer.h):
     * none by default, so a recording shows the world alone. */
    renderer_draw_overlay(r, r->capture_texture, &full, r->capture_layers);

    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(r->cmd);
    SDL_GPUTextureRegion from = {
        .texture = r->capture_texture, .w = (Uint32)GAME_WIDTH, .h = (Uint32)GAME_HEIGHT, .d = 1,
    };
    SDL_GPUTextureTransferInfo to = { .transfer_buffer = r->capture_buffer, .offset = 0 };
    SDL_DownloadFromGPUTexture(copy, &from, &to);
    SDL_EndGPUCopyPass(copy);

    if (r->capture_fence != NULL) {   /* a frame nobody read: forget its fence */
        SDL_ReleaseGPUFence(r->gpu, r->capture_fence);
    }
    r->capture_fence = SDL_SubmitGPUCommandBufferAndAcquireFence(r->cmd);
    r->cmd = NULL;
}

const void *renderer_capture_map(Renderer *r)
{
    if (r->capture_fence == NULL) {
        return NULL;   /* no captured frame (e.g. the window is minimised) */
    }
    /* Block until the GPU has finished the copy. The fence is then spent. */
    SDL_WaitForGPUFences(r->gpu, true, &r->capture_fence, 1);
    SDL_ReleaseGPUFence(r->gpu, r->capture_fence);
    r->capture_fence = NULL;
    return SDL_MapGPUTransferBuffer(r->gpu, r->capture_buffer, false);
}

void renderer_capture_unmap(Renderer *r)
{
    SDL_UnmapGPUTransferBuffer(r->gpu, r->capture_buffer);
}

const char *renderer_capture_format(const Renderer *r)
{
    switch (r->output_format) {
    case SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM:
    case SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM_SRGB:
        return "bgra";
    case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM:
    case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB:
        return "rgba";
    default:
        return NULL;
    }
}
