# M0 verification record

M0 is a source/bootstrap milestone, not a finished Desktop/Android product.

## Implemented

- Portable shared C++17 Core with a self-contained strict JSON parser.
- Scene Plan parser/serializer/validator: 2–12 scenes, allowed enums only, UTF-8 text limit, unknown-property rejection, and duplicate JSON key rejection.
- Style Pack loader/validator and three initial data-only packs: `neon_bento`, `bold_quote`, `real_estate_fast`.
- Two-attempt model-planner contract with deterministic rule-based fallback. M0 intentionally has no Qwen runtime and therefore exercises the fallback path.
- FFmpeg CLI prototype for a 720×1280, 30fps MP4 with sequential animated cards and procedural SFX only (no music).
- CLI and standalone `vz-scene-validate` utility.
- Architecture, scene/style schema, privacy, licensing, cloud setup, mobile bridge and model-container documentation.
- GitHub Actions workflow definitions; these have not yet run because the repository has not been pushed to GitHub.

## Local verification performed

- Fresh CMake Release configure: passed.
- Fresh C++ build: passed.
- CTest `vz-core-tests`: passed.
- Direct Core test executable from repository root: 29 checks passed.
- Audio-policy integration smoke test: passed (one AAC 48kHz stereo procedural-SFX stream, no separate music track; M0 intentionally has no TTS voice).
- Sample Scene Plan against JSON Schema: passed.
- All three Style Packs against JSON Schema: passed.
- CLI rendered a sample MP4 using the system `libx264` development encoder.
- `vz-scene-validate` accepted the generated plan.
- FFprobe verified the demo: H.264, 720×1280, 30fps, one AAC 48kHz stereo SFX-only audio stream, 18 seconds. The sample has no TTS voice yet and no music.

The system `libx264` development demo is a validation sample, not an FFmpeg runtime package for commercial redistribution. The intended release path is a separately pinned LGPL-compatible FFmpeg build with OpenH264 enabled and its notices included.

## Not implemented / not tested

- Qwen2.5 GGUF inference through llama.cpp.
- Arabic TTS engine/voice and final voice-plus-SFX mix (M1).
- SHA-256 WAV cache for generated whoosh/click SFX (M1). No music generation is permitted.
- Qt Windows UI and Windows installer.
- Android NDK/JNI integration, Android rendering, and APK.
- `.vzmodel` encryption, model manifest signing, Ed25519 offline licensing and HWID binding.
- Cloudflare Worker/R2/D1 deployment and remote update/upload endpoints.
- 100-case evaluation harness and LoRA training/pack publication pipeline.
- GitHub-hosted CI; no remote repository exists yet.

## Legal release gate

The requested Piper MIT description conflicts with the currently maintained upstream path. See `docs/LICENSING.md` and `LICENSES/THIRD_PARTY_NOTICES.md`. M1 must not vendor a Piper engine/Arabic voice until VZID has approved an appropriate engine and voice licensing route.
