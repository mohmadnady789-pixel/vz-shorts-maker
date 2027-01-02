# Changelog

## 0.1.1 — desktop update support and M2 usability fixes

- Built the Windows desktop executable as a GUI-subsystem application so normal launches do not show a command prompt.

- Added a user-triggered GitHub Releases update check in Settings; no background polling or telemetry is used.
- Added SHA256-verified incremental update archives containing the app executable, styles, UI resources, and license notices while excluding FFmpeg and Qt runtimes.
- Added a post-exit update helper with an allowlisted payload, per-user/per-machine permission handling, and best-effort rollback.
- Clarified Windows Arabic SAPI availability and WAV-mode selection; the WAV picker is enabled only when WAV mode is selected.

## Unreleased — consolidated 10 procedural styles

- Added the final ten StylePacks, mandatory caption boxes, persistent news top bar, and schema-v3.1 ScenePlan optional fields.
- Added a deterministic procedural vector illustration registry and style-specific procedural compositions. Scene timing uses half-open intervals; stat values and Arabic labels render separately to avoid RTL/LTR overlap.
- Added per-style ScenePlan examples, ten eval-harness cases, visible-caption and frame-hash acceptance checks, no-external-asset/network checks, and an offline SILMA adapter.
- Production CLI rendering now requires local speech audio; SFX-only renders require explicit `--sfx-preview` and are marked test-only.
- TTS end-to-end acceptance remains gated on a locally installed SILMA model and a licensed speaker reference WAV; no voice sample is bundled.

## Unreleased — M1 core pipeline progress

- Added CLI version, dry-run, plan-file output, installation verification, and encoder verification commands.
- Corrected `--plan-only` to persist the validated plan JSON at `--out`.
- Raised the procedural renderer output to 1080×1920 at 30fps and expanded the integration smoke test to assert video dimensions, frame rate, duration, and SFX-only audio.
- Added CLI regression coverage for version/help, dry-run JSON, and plan-file persistence.
- Arabic TTS, local Qwen inference, SFX WAV caching, loudness normalization, and production UI remain unimplemented.

## 0.1.0 — M0 bootstrap

- Established the VZ Shorts Maker product boundary and shared C++17 Core structure.
- Added a strict Scene Plan JSON parser/validator with unknown-property rejection.
- Added Style Pack parsing and three initial style data files.
- Added deterministic Rule-Based fallback and two-attempt planner contract.
- Added CLI MP4 prototype using FFmpeg drawtext and procedural SFX only.
- Applied the owner audio amendment: no music generation, voice + clean SFX only; migrated StylePack audio fields and CI checks.
- Added unit tests, GitHub Actions workflow definitions, an M0 verification record, and architecture/security/license documentation. The repository now has a remote; earlier Actions jobs failed before hosted runner assignment, and the current 10-style workflow is included for the feature branch.

Not included yet: Qwen/llama.cpp inference, Arabic TTS, desktop Qt UI, Android UI/JNI, encrypted models, production Ed25519 licenses, and Cloudflare deployment.
