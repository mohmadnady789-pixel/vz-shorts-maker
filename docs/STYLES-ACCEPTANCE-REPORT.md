# VZ Shorts Maker — Consolidated 10 Styles Acceptance Report

Date: 2026-12-31  
Target branch: `feature/m1-styles-all-10`  
PR target: `develop`  
ScenePlan schema: v3.1

## Acceptance outcome

- All ten named style packs are present and pass the C++/Python policy validators.
- Ten procedural preview MP4s were generated at 1080×1920, 30 fps, H.264, AAC 48 kHz stereo.
- All previews are between 20 and 25 seconds. They contain procedural non-tonal `whoosh`/`click` SFX only; they contain no music and no spoken TTS. Each preview is explicitly marked `NO_MUSIC_SFX_PREVIEW`.
- Every style has a mandatory caption box. The test samples actual bright caption glyphs and the backing panel in four scene positions, not merely the style JSON flag.
- `news_alert` includes the red top bar with exact text `خبر عاجل`; its visual acceptance check passed.
- `learn_steps` uses a light background with dark text; its visual acceptance check passed.
- Scene overlays use half-open time windows so the outgoing and incoming scene do not overlap on a boundary frame. Numeric stats and Arabic labels are rendered separately to avoid RTL/LTR collisions.
- The final encoded AAC audio tracks were measured after encoding. Integrated loudness for every style is within -14 LUFS ±1; true peak is ≤ -1 dBTP.
- Each style was independently rendered a second time. The decoded video-frame SHA-256 and decoded audio-sample SHA-256 matched between the original and repeat render for all ten styles.
- Source/package policy check passed: no bundled external image or audio assets. The renderer has no outbound network path. The SILMA Python adapter requests offline model loading and blocks Python socket connection APIs.

## Per-style measured output

| Style | Duration | Integrated LUFS | True peak dBTP | Caption/visual | Repeat hashes | Video SHA-256 | Audio SHA-256 |
|---|---:|---:|---:|---|---|---|---|
| `neon_bento` | 20s | -14.4 | -2.2 | PASS | PASS | `49833eebb89b…` | `e13f4b6cab6c…` |
| `bold_quote` | 20s | -14.4 | -2.2 | PASS | PASS | `54ddc9fbdf79…` | `e13f4b6cab6c…` |
| `real_estate_fast` | 20s | -14.4 | -2.2 | PASS | PASS | `fec3f692740f…` | `e13f4b6cab6c…` |
| `explainer_doc` | 20s | -14.4 | -2.2 | PASS | PASS | `16a42cd84ced…` | `e13f4b6cab6c…` |
| `dark_ui_infographic` | 20s | -14.4 | -2.2 | PASS | PASS | `aed7d329d80d…` | `e13f4b6cab6c…` |
| `islamic_reminder` | 20s | -14.4 | -2.2 | PASS | PASS | `c5fb3537ee62…` | `e13f4b6cab6c…` |
| `news_alert` | 20s | -14.4 | -2.2 | PASS | PASS | `75dc794121d5…` | `e13f4b6cab6c…` |
| `tech_breakdown` | 20s | -14.3 | -1.9 | PASS | PASS | `9482bf9aaa28…` | `e13f4b6cab6c…` |
| `finance_pulse` | 20s | -14.1 | -1.6 | PASS | PASS | `44b1af965309…` | `e13f4b6cab6c…` |
| `learn_steps` | 25s | -14.9 | -2.2 | PASS | PASS | `0bfe60592647…` | `1b66b7283961…` |

## Full decoded-stream SHA-256

The results file in the demo archive contains the complete hashes. Short prefixes are shown in the table above; full hashes are repeated below.

- `neon_bento` video: `49833eebb89b7282ac4bb8d4515ff6dfff9ab7e11b8b9e27b97ede7b1059f27d`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `bold_quote` video: `54ddc9fbdf79de5bc75161ae5d5a862c28cc3e1c5a77477efc81d77795b90e72`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `real_estate_fast` video: `fec3f692740f568fa07fb2b900566fe91848436d79d150e4e7114fa4ac032f88`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `explainer_doc` video: `16a42cd84ced32812c6b582c6dfd82d6644babe943f5a00add3fcb285931c501`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `dark_ui_infographic` video: `aed7d329d80ddca24cd7ac6de21704951f98259fd74d407c919cbd2b9734ab12`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `islamic_reminder` video: `c5fb3537ee622673bad348336ee566051e25441d2f1f999b4f1dc78d47a9e72e`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `news_alert` video: `75dc794121d56c53418b5036912a9f5884386020085973f6bef3126736e457d0`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `tech_breakdown` video: `9482bf9aaa2815d25cd6d8aa533737e01d81e8d5b33689dcfa084a95578f3eac`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `finance_pulse` video: `44b1af965309c7f6175ba02a5b1339366b075405f582e964048bd677e502965e`  
  audio: `e13f4b6cab6ce35c7ccc1092b04167a843e16c264e97f033bbe20d7ba8ae7fae`
- `learn_steps` video: `0bfe60592647e1f0ce532ec35bba5f4013a2dec573afd6998ef190683fbd6d34`  
  audio: `1b66b72839610c9ab328b6ca67823be8fdfc6803588afb45082e022cb1e2cae4`

## Executed checks

- CMake Release configure/build: PASS.
- CTest: 6/6 PASS (Core/schema, CLI smoke, ten-style validator, eval harness, no-external-assets/network policy, SILMA scene-alignment checks).
- Voice profile metadata tests: 6/6 PASS.
- Python syntax compilation: PASS.
- Per-style FFprobe, duration, AAC/H.264, loudness, true-peak, caption and visual checks: 10/10 PASS.
- Independent repeat renders and decoded video/audio determinism comparisons: 10/10 PASS.
- Archive asset scan: PASS; source distribution contains no image/audio media assets or model weights.

## Explicit limitations and release blockers

1. **Arabic TTS is not demonstrated in these MP4s.** SILMA package/weights were not installed in the build environment and no rights-cleared local reference recording plus transcript was supplied. The MP4s are SFX-only style previews, not end-to-end narrated outputs. Production rendering rejects missing speech audio; SFX-only rendering is a test-only explicit mode.
2. SILMA licensing must be evaluated by artifact: upstream source code is MIT, model weights are Apache-2.0, and the upstream default reference voice is demo-only/non-commercial. Every reference voice recording has separate rights and consent requirements. Pin exact version and weight hashes before distribution. See the [official SILMA repository](https://github.com/SILMA-AI/silma-tts).
3. Qt development libraries were unavailable; the backend-neutral procedural geometry and Core renderer compiled, but the Qt/QPainter desktop adapter was not compiled in this environment. Android packaging and production desktop UI are not complete.
4. The no-network result is based on source inspection and runtime Python socket blocking. An operating-system packet capture/firewall audit was not performed.
5. The complete source tree is present on GitHub in `feature/m1-styles-all-10` (initial consolidated source commit `5653f9ff0a5688c534aa71a0c4e6eacaf4434d59f5f97d1cf97459c53ba5449b`). The first Actions attempts for that commit failed before any build or test step. The logs now establish the actual cause: the repository uses SHA-256 Git objects while the runner's checkout initialized a SHA-1 repository (`mismatched algorithms: client sha1; server sha256`). M1.5 sets `GIT_DEFAULT_HASH=sha256` before every checkout, explicitly selects the triggering ref, fixes the repeat-artifact paths and build-directory resolution, installs NumPy in every Python-test job, and builds FFmpeg with `libopenh264`. The feature history is now one commit directly on the current `develop` head (ahead 1, behind 0). `main` remains unchanged.
6. This is a validated procedural preview milestone, not the final v1.0 commercial release. TTS model provisioning, commercial voice clearance, Qt UI, Android build, packaging, and remote GitHub Actions green runs remain release gates.

## Audio policy

No music is generated or mixed. Only seeded, deterministic, non-tonal whoosh/click SFX are emitted in preview mode. Scene audio alignment is implemented in the local SILMA adapter and has unit tests, but model inference and a licensed speaker reference remain unverified in this environment.
