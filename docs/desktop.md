# Windows Desktop — M2

Qt 6.6 Widgets shell shares the C++17 core. The Windows target is built with the GUI subsystem (`WIN32`), so launching VZ Shorts Maker from its Start Menu or desktop shortcut does not open a separate console window. The M2 binary is x86_64 and requires Windows 10 1809 or later (or Windows 11); Qt 6.6 does not provide a supported Windows 7/8 or 32-bit target. RenderWorker performs deterministic ScenePlan creation and shared-core MP4 rendering on QThread. Cancellation is propagated to the FFmpeg child process and local SAPI PowerShell process.

The free default voice uses Windows System.Speech/SAPI if an Arabic voice is already installed. It is local; the app never downloads voices. Availability depends on Windows language packs. WAV import is supported. Lite does not contain neural model weights.

My Voice is optional and off by default. Neural cloning is not claimed as working until an approved checkpoint, local runtime, consent, encryption, deletion, offline and voice-quality tests pass.

## Optional incremental updates

The Settings page has a manual Check for updates action. It contacts the public GitHub Releases API only after the user presses that button. It does not run a background check, collect telemetry, or upload video/audio/project content.

A published stable release can include VZ-Shorts-Maker-Update.zip. The app checks the release tag and SHA256SUMS.txt, validates the patch SHA-256, then downloads the patch to the user's local application-data directory. The patch is restricted to vz-shorts.exe, StylePack JSON files, UI resources, and license notices. FFmpeg and Qt runtime dependencies are deliberately excluded to keep ordinary code/UI bug-fix updates much smaller than the full installer. The app closes before the helper replaces files; protected install locations may require a Windows UAC prompt. The helper validates its allowlisted paths and attempts to restore previous files if copying fails.

Changes to FFmpeg, Qt DLLs/plugins, or other runtime dependencies require the full Setup EXE. GitHub Releases must be published (not left as drafts) for the in-app updater to discover them. Feature-branch Actions artifacts are for testing and are not automatically treated as public update releases.

## Build and test

File map: main.cpp (entry, app version and install verification), main_window (navigation), style_gallery (ten StylePacks), editor_form (content and voice controls), render_worker (local speech and renderer), result_screen (output), settings (privacy and update UI), about_licenses, resources (dark QSS), installer/windows/installer.nsi (NSIS).

Manual test: install per-user and per-machine; confirm ten styles; render Arabic text with an installed Arabic SAPI voice; test missing voice failure; import WAV; cancel worker; run --verify-install; inspect 1080x1920/30fps output for speech and procedural SFX only; confirm no music/external images/facial features; test update check with and without a published newer stable release; verify patch SHA rejection and per-user/per-machine update application; confirm FFmpeg/Qt runtime files remain untouched; uninstall and inspect registry/shortcuts.
