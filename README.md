# VZ Shorts Maker

**Offline-first, style-based Shorts generator for VZID.**

> **VZ Shorts Maker — No Music. Voice + Clean SFX Only.**
> Export the voice and clean procedural effects; add music yourself inside TikTok, Instagram Reels, or YouTube when publishing.

VZ Shorts Maker creates vertical 9:16 MP4 videos from a style pack, a title, and a description. The user chooses a style, enters text, presses **Create video**, and receives a rendered MP4. It is a generator, not a video editor: there is no timeline, manual clip assembly, or external AI API at runtime.

## Product rules

- One shared C++17 `core/` is the source of truth for Desktop and Android.
- Windows Desktop: Qt Widgets + QPainter + FFmpeg.
- Android: Kotlin/Compose + JNI to the same core; Canvas/Skia + FFmpeg mobile.
- Local-only scene planning: Qwen2.5 1.5B/3B Instruct GGUF Q4_K_M through llama.cpp. If the model returns invalid output twice, deterministic Rule-Based planning is mandatory.
- Audio policy: local voice TTS + procedural SFX only. VZ Shorts Maker never generates or mixes music; users may add music in the publishing platform.
- No OpenAI, Anthropic, Gemini, or other remote generation APIs at runtime.
- Cloudflare is optional and limited to updates and explicitly consented JSON training uploads. User video, audio, and images never upload.
- Never commit model weights, secrets, signing keys, or user datasets.

## M0 status

M0 bootstrap currently includes the shared C++17 core, strict Scene Plan parsing/validation, Style Pack parsing/validation, deterministic fallback planning, a CLI prototype, three style packs, unit tests, CI, and architecture/security documentation.

The CLI currently produces a vertical MP4 with procedural motion-graphics cards and generated SFX only; it does not generate music. **Arabic speech/TTS, local Qwen inference, encrypted model containers, production licensing, Windows GUI, and Android UI are not complete yet.** They are later milestones, not silently simulated features. The TTS engine and Arabic voice still require a commercial-license decision; see `docs/AUDIO.md` and `docs/LICENSING.md`.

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
  --vcodec libx264 \
  --out demo.mp4
```

On Windows, run `build\\Release\\vz-shorts.exe` and provide the same arguments. The default release encoder is `libopenh264` (the intended LGPL-friendly path, only when FFmpeg is compiled with `--enable-libopenh264`). The sample command selects `libx264` only for development environments that provide it; that development binary is not a distributable build. Add `--ffmpeg C:\\path\\to\\ffmpeg.exe` or `--font C:\\Windows\\Fonts\\arial.ttf` when they are not discoverable.

Validate a plan file with the strict Core validator:

```bash
./build/vz-scene-validate plan.json
```

Save a validated plan without rendering:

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
- `tools/`: schema validation, dataset curation, training, evaluation, and pack-building utilities.
- `cloudflare/`: optional Worker/D1/R2 scaffolding; no active credentials or production deployment.
- `docs/`: architecture and product contracts.
- `assets/`: placeholder directories for licensed fonts/icons and model download metadata; model weights are never committed.
- `local_memory/` and `dataset.jsonl`: runtime-generated user data only; excluded from Git and never uploaded without explicit consent.

## Important limitations

The current M0 CLI uses the deterministic planner and procedural SFX only. It does not yet synthesize Arabic speech, invoke Qwen, ship model weights, issue licenses, or provide the full Desktop/Android user interface. A local MP4 demo proves the first rendering path only; it is not an M6 release.


**Optional My Voice — 100% local, with consent.** User voice profiles are opt-in and Off by default; recording, profile creation, synthesis, and deletion are designed to remain on-device. No voice cloning is available in the current M0 build; see `docs/VOICE_CLONING.md` for the implementation contract and release gates.
