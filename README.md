# VZ Shorts Maker

**10 Procedural Shorts Styles — No Music, No Facial Features, 100% Local.**

Offline-first, style-based Shorts generator for VZID.

> **VZ Shorts Maker — No Music. Voice + Clean SFX Only.**
> Export the voice and clean procedural effects; add music yourself inside TikTok, Instagram Reels, or YouTube when publishing.

VZ Shorts Maker creates vertical 9:16 MP4 videos from a style pack, a title, and a description. The user chooses a style, enters text, presses **Create video**, and receives a rendered MP4. It is a generator, not a video editor: there is no timeline, manual clip assembly, or external AI API at runtime.

## Product rules

- One shared C++17 `core/` is the source of truth for Desktop and Android.
- Windows Desktop: Qt Widgets + QPainter + FFmpeg + local Nabra-7M Distill TTS (Node.js/ONNX Runtime Web WASM).
- Android: Kotlin/Compose + JNI to the same core; Canvas/Skia + FFmpeg mobile.
- Local-only scene planning: Qwen2.5 1.5B/3B Instruct GGUF Q4_K_M through llama.cpp. If the model returns invalid output twice, deterministic Rule-Based planning is mandatory.
- Audio policy: local Arabic Nabra TTS + procedural SFX only. VZ Shorts Maker never generates or mixes music; users may add music in the publishing platform.
- No OpenAI, Anthropic, Gemini, or other remote generation APIs at runtime.
- Cloudflare is optional and limited to updates and explicitly consented JSON training uploads. User video, audio, and images never upload.
- Never commit model weights, secrets, signing keys, or user datasets.

## Current core and styles status

The current source includes a shared C++17 Core, ScenePlan Schema v3.1, ten procedural StylePacks, a procedural illustration registry, deterministic rule-based fallback, CLI renderer, local SILMA adapter integration, and validation/test harnesses.

The CLI can render 1080×1920/30 procedural MP4s with captions and non-tonal whoosh/click SFX. Production rendering requires local Arabic speech (`--voice-reference` with a licensed local reference or `--voice-wav`); `--sfx-preview` is test-only and never silently replaces TTS. The Windows Desktop default is Nabra-7M Distill FP16 ONNX, downloaded on demand from Settings and used locally through a bundled Node.js/ONNX Runtime Web WASM runtime. Its model weights are not inside Setup; the user downloads them once. The default voice is one fixed MSA voice, and Arabic diacritics improve pronunciation. Qwen inference, full production Qt/Android UI, encrypted model containers and commercial packaging remain separate release gates.

## Build locally

Requirements: CMake 3.20+, a C++17 compiler, and FFmpeg in `PATH` for MP4 rendering.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Generate a first demo:

```bash
./build/vz-shorts \
  --title "خمس نصائح لإدارة الوقت" \
  --desc "ابدأ بأهم مهمة. قسّم يومك إلى فترات قصيرة. أغلق الإشعارات وقت التركيز." \
  --style neon_bento \
  --vcodec libopenh264 \
  --out demo.mp4
```

On Windows, run `build\\Release\\vz-shorts.exe` and provide the same arguments. The default release encoder is `libopenh264` (the intended LGPL-friendly path, only when FFmpeg is compiled with `--enable-libopenh264`). The sample command selects `libopenh264` only for development environments that provide it; that development binary is not a distributable build. Add `--ffmpeg C:\\path\\to\\ffmpeg.exe` or `--font C:\\Windows\\Fonts\\arial.ttf` when they are not discoverable.

For a test-only render without speech, explicitly use `--sfx-preview`; it is not a production output.

Validate a plan file with the strict Core validator:

```bash
./build/vz-scene-validate plan.json
```

Validate a plan without rendering:

```bash
vz-shorts --title "عنوان" --desc "وصف" --style bold_quote --out plan.json --plan-only
```

Check the local FFmpeg installation or a specific video encoder:

```bash
vz-shorts --verify-install
vz-shorts --verify-encoder --vcodec libopenh264
```

Run planning without writing a video or plan file:

```bash
vz-shorts --dry-run --title "عنوان" --desc "وصف" --style bold_quote
```

See `docs/M0-STATUS.md` for the tested M0 scope and outstanding checks. `PUBLISH-TO-GITHUB.md` explains how to create the private GitHub remote and push the prepared branches.

## Repository workflow

- `main`: release-only.
- `develop`: integration.
- `feature/*`: changes intended for PRs into `develop`.

Do not merge a milestone until its acceptance checks pass. See `docs/CHANGELOG.md` and `docs/ARCHITECTURE.md`.

## Folder map

- `core/`: shared C++17 planning, schema validation, model/TTS interfaces, rendering and voice/SFX contracts.
- `desktop/`: Windows Qt Widgets shell (later M2).
- `mobile/`: Android Compose + JNI shell (later M4).
- `styles/`: data-only style packs; adding a style must not require a new core renderer.
- `tools/`: schema validation, deterministic eval harness, offline SILMA adapter, dataset curation, training, and pack-building utilities.
- `cloudflare/`: optional Worker/D1/R2 scaffolding; no active credentials or production deployment.
- `docs/`: architecture and product contracts.
- `assets/`: placeholder directories for licensed fonts/icons and model download metadata; model weights are never committed.
- `local_memory/` and `dataset.jsonl`: runtime-generated user data only; excluded from Git and never uploaded without explicit consent.

## Windows Desktop (M2)

Qt 6.6 Widgets desktop shell shares the C++17 core (Windows 10 1809+ / Windows 11, x64). Lite uses installed Windows Arabic SAPI voices locally or a user WAV; no neural weights are bundled. My Voice remains optional and gated until an approved checkpoint and secure local profile lifecycle pass release gates. See docs/desktop.md and docs/VOICE_DEFAULT.md.

## Release gates still open

- The ten-style visual/render acceptance set is implemented and tested with procedural SFX-only previews. GitHub Actions workflow `.github/workflows/styles-acceptance.yml` runs the ten-style matrix and uploads one artifact per style. Those preview MP4s are not evidence of Arabic TTS output.
- The SILMA adapter and exact scene timing alignment are implemented, but end-to-end synthesis was not run here because the SILMA package/weights and a rights-cleared local reference voice were not installed. A licensed local reference recording and its transcript are required; no sample audio is bundled.
- Local Qwen inference, a finished Windows Qt desktop application, Android UI/JNI integration, signed commercial model packages and production installer/APK remain separate milestones. Qt development packages were not present in this Linux test environment, so the Qt adapter was not compiled here.
- Optional My Voice remains consent-gated and is not represented as a finished end-user recording/profile manager. See `docs/VOICE_CLONING.md` for its implementation contract and release gates.
