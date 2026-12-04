# Third-party notices

This engine uses the following third-party software. Their licences are reproduced or linked below. The AI models
at the end are not part of the engine: they are tools a game may use to make its own assets.

## Libraries

### SDL 3 (linked)
Simple DirectMedia Layer, https://libsdl.org

```
Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

### stb_image, stb_vorbis and stb_truetype (included in `src/third_party/`)
By Sean Barrett and contributors, https://github.com/nothings/stb. Available under the public domain (Unlicense) or
the MIT licence, at your choice; the full text is at the end of each source file. stb_truetype is used by the
build's font tool (`tools/bake_font.c`) only: none of it is in a program.

### Inter (the font files in `assets/fonts/`, and the atlases baked from them into the programs that draw with it)
By The Inter Project Authors, https://github.com/rsms/inter (release 4.1: `Inter-Regular.ttf` and
`Inter-SemiBold.ttf` from its `extras/ttf/`, unchanged). Copyright (c) 2016 The Inter Project Authors. Licensed under
the SIL Open Font License, Version 1.1; the full text is in `assets/fonts/Inter-LICENSE.txt`. The build turns the
two files into distance-field atlases (`tools/bake_font.c`, `render/sdffont.h`) that are compiled into the engine.

## Asset tools a game may use (not distributed)

The engine ships no art, music or video, and nothing made by these models is in this repository. They are the models
the asset scripts in `tools/` were used with; a game that uses one records what it made in its own
`assets/SOURCES.md` and keeps the model's licence with its assets. Pinned licence texts are in `assets/licenses/`
(its README says which file is which).

| Use | Model | Licence |
|---|---|---|
| Sprites and backgrounds | Z-Image-Turbo (Tongyi-MAI) | Apache 2.0, pinned |
| Edits of a sprite (variants, damage states) | Qwen-Image-Edit-2509 (Qwen team, Alibaba) | Apache 2.0 (verified 2026-11-27), pinned |
| Cut-outs (`tools/cutout.py`) | BiRefNet (github.com/ZhengPeng7/BiRefNet) | MIT, pinned |
| 4K upscaling | 4xNomosWebPhoto_RealPLKSR by Philip Hofmann (github.com/Phhofm/models), RealPLKSR architecture | CC BY 4.0 (attribution: this line), pinned |
| Music (`tools/gen_music.py`) | ACE-Step 1.5 | MIT, pinned |
| Organic sound layers (optional) | Stable Audio Open 1.0, Stability AI | Stability AI Community Licence ("Powered by Stability AI"), not pinned |
| Video loops and motion reference (baked by `tools/video_to_atlas.py`) | Wan 2.2 TI2V-5B (Wan-AI, Alibaba) | Apache 2.0, pinned |

## Build tools (not distributed)
glslc (shaderc, Apache 2.0), CMake, Ninja, Python 3 (the tuning baker and asset scripts).
