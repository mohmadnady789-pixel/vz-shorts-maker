# Windows Desktop — M2

Qt 6.6 Widgets desktop shell shares the C++17 core. The Windows target is built with the GUI subsystem (WIN32), so launching VZ Shorts Maker from its Start Menu or desktop shortcut does not open a separate console window. The M2 binary is x86_64 and requires Windows 10 1809 or later (or Windows 11); Qt 6.6 does not provide a supported Windows 7/8 or 32-bit target. RenderWorker performs deterministic ScenePlan creation and shared-core MP4 rendering on QThread. Cancellation is propagated to the FFmpeg child process and the local Nabra Node.js process.

## Arabic TTS

The default voice is Nabra-7M Distill, FP16 ONNX, Arabic MSA. The first model download is user-initiated from Settings and is stored outside the installation folder, so the model survives normal application updates and does not inflate the Setup EXE with weights. Both files are pinned to a Hugging Face revision and validated using SHA-256 before atomic storage. Inference is local through the bundled Node.js runtime and ONNX Runtime Web WASM; it is configured for CPU/WASM and one thread for broad compatibility. A WAV import remains available as an alternative.

Nabra is a single fixed MSA voice, not a dialect pack and not voice cloning. Arabic diacritics improve pronunciation. Egyptian/Levantine/Iraqi/Gulf engines remain separate extension candidates and are not advertised as available until integrated and tested. Windows SAPI is no longer a dependency.

The bundled Nabra implementation has Apache-2.0 licensing for its main package, plus GPL-licensed eSpeak NG / phonemizer-derived components and MIT ONNX Runtime Web. The installer includes notices and corresponding source archives for the GPL components. See LICENSES/TTS_AND_VOICE.md and tts-runtime/licenses.

## Optional incremental updates

The Settings page has a manual Check for updates action. It contacts the public GitHub Releases API only after the user presses that button. It does not run a background check, collect telemetry, or upload video/audio/project content.

A published stable release can include VZ-Shorts-Maker-Update.zip. The app checks the release tag and SHA256SUMS.txt, validates the patch SHA-256, then downloads the patch to the user's local application-data directory. The patch is restricted to vz-shorts.exe, StylePack JSON files, UI resources (including the Nabra adapter script), and license notices. FFmpeg, Qt runtime dependencies, Node.js and Node modules are deliberately excluded to keep ordinary code/UI bug-fix updates much smaller than the full installer. The Nabra voice model itself is never overwritten by program updates. Changes to Node.js, ONNX runtime dependencies, FFmpeg, Qt DLLs/plugins, or other runtime dependencies require the full Setup EXE. GitHub Releases must be published (not left as drafts) for the in-app updater to discover them. Feature-branch Actions artifacts are for testing and are not automatically treated as public update releases.

## Build and test

The Windows CI builds Qt, FFmpeg with OpenH264, and a portable Node.js TTS runtime. It downloads the pinned Nabra files in a smoke-test step, checks their SHA-256 values, then performs real Arabic synthesis and validates the resulting WAV before packaging. The setup package contains the runtime and notices, not the neural model weights.

Manual test: install per-user and per-machine; confirm ten styles; open Settings and download Nabra; create an Arabic video using MSA speech; test no-model guidance, model download cancellation, SHA rejection, WAV import and worker cancellation; inspect 1080x1920/30fps output for voice and procedural SFX only; confirm no music/external images/facial features; confirm app launches without a console window; test updater patch SHA rejection and per-user/per-machine update application; confirm the Nabra model and FFmpeg/Qt/Node runtime files remain untouched by incremental updates; uninstall and inspect registry/shortcuts.
