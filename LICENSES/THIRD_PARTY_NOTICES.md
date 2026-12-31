# Third-party license inventory

This file is an inventory, not a substitute for bundling the exact license and notice files for the exact versions distributed. No third-party models, voices, fonts, or binaries are bundled in the M0 source package.

| Component | Intended use | Current licensing status / release gate |
|---|---|---|
| Qwen2.5 1.5B/3B Instruct | local scene planner | The 1.5B model card declares Apache-2.0. Pin the exact GGUF conversion, retain notices, and verify the converter/quantizer's terms before redistribution. |
| llama.cpp | local GGUF runtime | MIT upstream; pin the exact revision and include its upstream license when integrated. |
| Piper legacy `rhasspy/piper` | local TTS runtime | Archived upstream repository declares MIT. It was archived on 2025-10-06; this is not the actively maintained successor. Review its bundled dependencies and the exact voice model independently. |
| Piper maintained `OHF-Voice/piper1-gpl` | possible maintained local TTS runtime | Engine declares GPL-3.0-or-later. Do not bundle/link it into a proprietary VZID distribution until the licensing route is reviewed and approved. Each voice has separate provenance/terms; ship its `MODEL_CARD`. |
| FFmpeg | local rendering/encoding | Use a pinned LGPL-only shared build for proprietary distribution, with exact configure flags and all notices. If GPL components are enabled, obligations change. The development demo may use the system `libx264` encoder and is not a distributable runtime. |
| OpenH264 | intended H.264 release encoder | FFmpeg must be built with `--enable-libopenh264`; include the applicable OpenH264 binary/patent notices and exact version information. |
| Cairo / Tajawal / Noto Arabic fonts | Arabic typography | Verify exact font file license and preserve copyright/OFL texts for every redistributed font. Fonts are not bundled in M0. |

## Piper legal decision — blocks M1 production integration

The original specification describes Piper as MIT. That description is true of the archived `rhasspy/piper` repository, but its own repository points development to `OHF-Voice/piper1-gpl`, whose engine is GPL-3.0-or-later. The maintained project also says voice licenses come from the training corpus/voice author and are not granted by the Piper project. Therefore M0 keeps only a TTS abstraction and does not vendor Piper. Before M1, VZID must choose a reviewed implementation/version and a commercially redistributable Arabic voice, or obtain any required commercial permissions. Do not infer voice rights from the engine license.

Authoritative upstream starting points:
- https://github.com/rhasspy/piper
- https://github.com/OHF-Voice/piper1-gpl/blob/main/docs/LICENSING.md
- https://github.com/OHF-Voice/piper1-gpl/blob/main/docs/COMMERCIAL_USE.md
- https://github.com/ggml-org/llama.cpp
- https://ffmpeg.org/legal.html
- https://ffmpeg.org/general.html#OpenH264
- https://huggingface.co/Qwen/Qwen2.5-1.5B-Instruct

Do not distribute any voice, model, font, or binary until its exact version, provenance, and license have been confirmed and recorded.


## Optional My Voice engine/checkpoint gate

See `LICENSES/TTS_AND_VOICE.md`. The candidate engine list is not an approval to bundle. Verify the exact source commit, engine license, checkpoint file and SHA-256, model/voice license, training-data provenance, dependencies, and commercial-use rights independently. Do not bundle XTTS v2 CPML, non-commercial F5-TTS checkpoints, or any undocumented checkpoint.
