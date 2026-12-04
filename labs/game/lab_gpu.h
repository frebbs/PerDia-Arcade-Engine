/* =============================================================================
 * game/lab_gpu.h: the GPU objects labs make, and the program's GPU shutdown
 *
 * A lab's draw is handed the 2D Renderer only. A lab that makes GPU objects
 * of its own (a texture, a font atlas) keeps them on the draw side of the
 * lab's .c file (file-scope 'static's, never in the lab's state struct, which
 * owns no pointer and is compared byte for byte). They borrow the renderer's
 * device, so they must be released BEFORE it goes: a lab that makes some hands
 * a release function to lab_gpu_on_release when it makes them, and
 * labs_gpu_shutdown (named GAME_GPU_SHUTDOWN in game/game_info.h) calls every
 * such function, the last registered first. A release function zeroes what it
 * released and the lab's "made" flag, so a new device (after a GPU reset)
 * makes them again. Nothing here allocates: the list is a fixed array.
 * ============================================================================= */
#pragma once

#include <stdbool.h>

/* How many labs may register a release function (lab_gpu_on_release). */
enum { LAB_GPU_MAX_RELEASES = 16 };

/* A lab's function that releases the GPU objects it made and forgets them. */
typedef void (*LabGpuRelease)(void);

/* Asks labs_gpu_shutdown to call 'release' before the device goes.
 * Call it when the lab makes its GPU objects; the same function given
 * twice is kept once. False (logged): the list is full. */
bool lab_gpu_on_release(LabGpuRelease release);

/* The program's GPU shutdown hook (GAME_GPU_SHUTDOWN, game/game_info.h):
 * the open lab's leave function (lab_leave: the program is ending), then
 * every registered release function, the last first. The engine calls it
 * once the GPU is idle. 'gpu' is unused. */
struct SDL_GPUDevice;
void labs_gpu_shutdown(struct SDL_GPUDevice *gpu);
