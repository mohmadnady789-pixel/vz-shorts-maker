# M2 Desktop implementation report

## Scope implemented in source
- Qt 6.6 Widgets desktop shell and CMake target linked to vz_core, Qt6::Widgets and Qt6::Network.
- Style gallery loads the ten JSON StylePacks through the shared core parser.
- Editor form accepts Arabic title/description, style selection, WAV input and output path.
- RenderWorker uses QThread, deterministic ScenePlan fallback and the shared core renderer.
- Result, settings and license/about screens; dark QSS resource.
- Windows SAPI local Arabic voice path is included as a free option when an Arabic Windows speech pack is installed. No cloud voice API or automatic download.
- My Voice remains explicitly gated: the repository contains a strict metadata validator and a written consent/privacy contract only; there is no enrollment UI, encrypted profile store, inference engine or generated My Voice speech. The UI does not claim it works.
- NSIS installer source includes proprietary and third-party license pages, shortcuts, registry, uninstaller and post-install --verify-install.
- Windows CI workflow builds Qt 6.6.2, builds FFmpeg from source in an LGPL configuration with OpenH264, runs CTest, deploys Qt, produces CPack packages, Setup EXE, Portable ZIP, checksums and source ZIP. A draft release is configured for v* tags.

## Important limitations / not yet accepted
- No local Windows build was run; CI is the required builder.
- CI has not yet completed successfully. A green M2 build is not claimed.
- The Windows SAPI voice is only available if an Arabic Windows voice package is installed; it is not a bundled Arabic voice model.
- Nabra-82M is an Apache-2.0-declared candidate for a separate optional model package. Its exact checkpoint/dependencies/voicepack and redistribution notices require a pinned compliance review before shipping; it is not integrated as a working runtime default in this source.
- My Voice cloning runtime is not implemented; only the existing M1 consent/metadata foundation is present.
- RenderWorker passes an atomic cancellation token into the shared core. FFmpeg is terminated during an active render, and the local PowerShell SAPI process is killed when cancellation is requested. The UI reports cancellation and removes partial output.
- Bundles Noto Sans Arabic variable font under SIL OFL 1.1. The app mark is drawn programmatically with QPainter; no image/audio files are bundled.

## Platform compatibility
- Qt 6.6.2 desktop package is x86_64 and targets Windows 10 version 1809 or later and Windows 11. Windows 7/8 and 32-bit Windows are not supported by this Qt 6 desktop build; a separate Qt 5.15 legacy edition would be required for those systems.

## CI requirements
- Windows runner with Visual Studio 2022, Python 3.11, Qt 6.6.2 MSVC 2019 64-bit (qtmultimedia module), MSYS2 UCRT64, FFmpeg 6.1.1 source, OpenH264 2.4.1 source, NSIS and 7-Zip.
- FFmpeg configure must remain LGPL-only, with --enable-libopenh264, drawtext dependencies, no GPL/nonfree options and no libx264.
- CI must pass CMake configure/build, CTest, app --verify-install, installer creation and artifact upload.

## Manual test checklist
1. Install Setup EXE in per-user and per-machine modes.
2. Confirm ten styles load and each can be selected.
3. Generate a video using an installed Arabic SAPI voice.
4. Test missing Arabic SAPI voice and confirm a clear actionable error.
5. Import a locally recorded WAV and render.
6. Cancel while planning, SAPI TTS and active FFmpeg rendering; confirm the worker stops and partial MP4 output is removed.
7. Verify 1080x1920, 30 FPS, voice plus procedural non-tonal SFX only.
8. Confirm no music, external images, faces, runtime API calls or automatic model downloads.
9. Run --verify-install and confirm FFmpeg, drawtext and libopenh264 checks.
10. Uninstall and confirm shortcuts, registry and installed files are removed.
