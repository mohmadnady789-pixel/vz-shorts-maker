# VZ Shorts Maker — M1.5 10-Style Acceptance Report

**Validation date:** 2027-01-01  
**Validated code commit:** `fcf86f80809b6a70bf8416f75db982b75dadbd902b407f9eef6c65dddc60225f`  
**Branch:** `feature/m1-styles-all-10`  
**PR target:** `develop`  
**ScenePlan schema:** v3.1

## Acceptance result

**PASS — 10/10 styles rendered and verified**

All ten procedural preview videos rendered using FFmpeg built with `libopenh264`. Each MP4 passed FFprobe and visual/audio acceptance checks:

- Video: H.264, 1080×1920, 30 fps.
- Audio: AAC, 48 kHz, stereo.
- Duration: 20 seconds per style except `learn_steps` at 25 seconds.
- Captions: Arabic caption glyphs and backing panels were detected in all four scenes.
- `news_alert`: red breaking-news top bar visual check passed.
- `learn_steps`: light-background visual check passed.
- Loudness: integrated loudness within -14 LUFS ±1 LU; true peak below -1 dBTP.
- Audio policy: SFX-only preview with procedural non-tonal whoosh/click. No music and no spoken TTS.

Every style was rendered independently a second time. The decoded video-frame SHA-256 and decoded audio-sample SHA-256 matched exactly for all ten pairs.

## Per-style measured output

| Style | Duration | Integrated LUFS | True peak dBTP | Render | Repeat hashes |
|---|---:|---:|---:|---|---|
| `neon_bento` | 20s | -14.4 | -2.2 | PASS | PASS |
| `bold_quote` | 20s | -14.4 | -2.2 | PASS | PASS |
| `real_estate_fast` | 20s | -14.4 | -2.2 | PASS | PASS |
| `explainer_doc` | 20s | -14.4 | -2.2 | PASS | PASS |
| `dark_ui_infographic` | 20s | -14.4 | -2.2 | PASS | PASS |
| `islamic_reminder` | 20s | -14.4 | -2.2 | PASS | PASS |
| `news_alert` | 20s | -14.4 | -2.2 | PASS | PASS |
| `tech_breakdown` | 20s | -14.4 | -2.2 | PASS | PASS |
| `finance_pulse` | 20s | -14.4 | -2.2 | PASS | PASS |
| `learn_steps` | 25s | -14.9 | -2.2 | PASS | PASS |

The complete video-frame and audio-sample hashes are recorded in `styles-acceptance-results.json` in the GitHub Actions artifact `vz-shorts-maker-10-style-acceptance`.

## CI results on the validated code commit

- **Core CI #20:** PASS on Windows 2022 and Ubuntu 24.04. Includes CMake configure/build, CTest, Python dependencies, OpenH264 verification, CLI demo render, No Music policy, and My Voice metadata policy.
- **10 Style Acceptance #10:** PASS. Includes Core/policy tests, My Voice metadata tests, Python module compile, FFmpeg/OpenH264 build, renderer build, encoder verification, source archive creation, all ten MP4 acceptance checks, independent repeat renders, decoded video/audio hash comparisons, and artifact upload.

Both successful runs were triggered by the push to `feature/m1-styles-all-10`, on the validated code commit above. See [Core CI #20](https://github.com/mohmadnady789-pixel/vz-shorts-maker/actions/runs/53071418937) and [10 Style Acceptance #10](https://github.com/mohmadnady789-pixel/vz-shorts-maker/actions/runs/53071418857).

## M1.5 changes confirmed

1. Removed stale checkout-SHA assumptions. All checkout actions explicitly use `github.ref`; CI initializes Git with `GIT_DEFAULT_HASH=sha256`, matching this repository's SHA-256 object format.
2. Fixed repeat video path agreement between `render_repeat.py`, determinism checks, and artifact upload.
3. Made `styles_validate.py` accept `--build-dir`; CMake passes the actual target executable directory, including Visual Studio multi-config builds.
4. Installed NumPy (and `soundfile` where required) in Python-test jobs.
5. Updated the acceptance report, master specification (10 styles), and TTS licensing text (SILMA v1 selected, with rights/release gates).
6. Added FFmpeg CI setup with `--enable-libopenh264`; removed the unsupported `-preset` argument from the renderer.
7. Fixed Windows `min/max` macro collisions using `NOMINMAX`.
8. Set explicit UTF-8 decoding in Windows Python subprocess tests and corrected multi-config executable paths.
9. Added an explicit SFX-preview flag to the Core CI demo.
10. Added `workflow_dispatch` to this Style Acceptance workflow so it can be manually launched on a selected branch.
11. Replaced the remaining `libx264` command examples in `README.md` and `tests/styles_determinism.py` with `libopenh264`; no active command in source, tests, or examples invokes `libx264`.

## Licensing, audio and privacy limitations

- No music is generated or mixed. Only deterministic, non-tonal whoosh/click SFX are emitted in preview mode.
- **These previews do not demonstrate Arabic TTS.** SILMA runtime/model inference and a rights-cleared local reference voice plus transcript were not included in this render test. The previews are SFX-only acceptance outputs, not end-to-end narrated videos.
- SILMA source/model licensing and the reference speaker's separate rights/consent must be reviewed and pinned before distribution.
- The archive contains source and documentation only; it does not bundle external image/audio assets or model weights.
- The no-network result is based on source inspection and runtime Python socket blocking; an OS packet-capture/firewall audit was not performed.

## Remaining product work (not M1.5 CI blockers)

Qt desktop adapter compilation, production desktop UI packaging, Android packaging, SILMA model provisioning/inference, and commercial voice clearance remain separate release work. This report validates the M1.5 procedural rendering and CI acceptance scope; it does not claim a final v1.0 commercial release.

## Audio policy

No music. Only local speech in a future licensed production path and procedural non-tonal whoosh/click SFX are permitted. Current acceptance MP4s contain SFX only.
