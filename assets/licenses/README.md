# Licences of the models behind the asset tools

The engine ships no art, music or video (CLAUDE.md, "Working rules": art is a game's own business). What is under
`assets/` is the engine's own:

| Folder | What it is | Licence |
|---|---|---|
| `fonts/` | Inter (Regular and SemiBold), unchanged from the Inter project's release 4.1; the build bakes them into distance-field atlases | SIL Open Font License 1.1, [Inter-LICENSE.txt](../fonts/Inter-LICENSE.txt) (THIRD-PARTY-NOTICES.md) |
| `shaders/` | the renderer's GLSL shaders | MIT, as the code ([LICENSE](../../LICENSE)) |
| `styles/` | the interface's looks as text (`neon.style`, `clean.style`, `round.style`) | MIT, as the code |
| `licenses/` | this folder: pinned licence texts, below | each text's own |

Sound effects are synthesised in code (`src/audio/sfx.c`); no third-party audio ships.

## The pinned licences

The texts in this folder are pinned copies (retrieved **2026-11-26** from the sources named at the top of each file)
of the licences of the models used with the asset tools in `tools/` while the games the engine grew from were made.
None of these models, and nothing they made, is in this repository. A game that makes its own assets with them keeps
its prompts, seeds and models in its own `assets/SOURCES.md`, and may carry this folder in its release
(`PERDIA_GAME_RELEASE_FILES`, docs/guide/10-releases.md).

| Model | Used for | Licence | File |
|---|---|---|---|
| Z-Image-Turbo (Tongyi-MAI), weights from the ComfyUI repackage `Comfy-Org/Z-Image-Turbo` (tagged apache-2.0) | sprites and backgrounds (`tools/clean_corners.py` cleans its output) | Apache 2.0 | [z-image-turbo_LICENSE.txt](z-image-turbo_LICENSE.txt) |
| Qwen-Image-Edit-2509 (Qwen team, Alibaba), weights `qwen_image_edit_2509_fp8mixed` from `Comfy-Org/Qwen-Image-Edit_ComfyUI` (tagged apache-2.0), verified 2026-11-27 | edits of a sprite | Apache 2.0 | [qwen-image-edit-2509_LICENSE.txt](qwen-image-edit-2509_LICENSE.txt) |
| ACE-Step 1.5 turbo, weights from `Comfy-Org/ACE-Step-1.5` (tagged apache-2.0) | music loops (`tools/gen_music.py`) | MIT (upstream `ace-step/ACE-Step-1.5`, since 2026-01-16) | [ace-step-1.5_LICENSE.txt](ace-step-1.5_LICENSE.txt) |
| BiRefNet (Peng Zheng et al., github.com/ZhengPeng7/BiRefNet), run through ComfyUI's loader on the CPU, verified 2026-11-28 | cut-outs (`tools/cutout.py`) | MIT | [birefnet_LICENSE.txt](birefnet_LICENSE.txt) |
| 4xNomosWebPhoto_RealPLKSR by Philip Hofmann (github.com/Phhofm/models), RealPLKSR architecture | 4K upscaling | CC BY 4.0 (attribution in THIRD-PARTY-NOTICES.md) | [4xNomosWebPhoto_RealPLKSR.txt](4xNomosWebPhoto_RealPLKSR.txt) |
| Wan 2.2 TI2V-5B (Wan-AI, Alibaba), weights `wan2.2_ti2v_5B_fp16` from `Comfy-Org/Wan_2.2_ComfyUI_Repackaged` (tagged apache-2.0), verified 2026-11-28 | video loops baked into frame atlases (`tools/video_to_atlas.py`) | Apache 2.0 | [wan-2.2_LICENSE.txt](wan-2.2_LICENSE.txt) |
