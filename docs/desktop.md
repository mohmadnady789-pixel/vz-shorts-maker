# Windows Desktop — M2

Qt 6.6 Widgets shell shares the C++17 core. The M2 binary is x86_64 and requires Windows 10 1809 or later (or Windows 11); Qt 6.6 does not provide a supported Windows 7/8 or 32-bit target. Qt Network is linked but no network manager, endpoint, telemetry or download is used. RenderWorker performs deterministic ScenePlan creation and shared-core MP4 rendering on QThread. Cancellation is propagated to the FFmpeg child process and local SAPI PowerShell process.

The free default voice uses Windows System.Speech/SAPI if an Arabic voice is already installed. It is local; the app never downloads voices. Availability depends on Windows language packs. WAV import is supported. Lite does not contain neural model weights.

My Voice is optional and off by default. Neural cloning is not claimed as working until an approved checkpoint, local runtime, consent, encryption, deletion, offline and voice-quality tests pass.

File map: main.cpp (entry and install verification), main_window (navigation), style_gallery (ten StylePacks), editor_form (content and voice controls), render_worker (local speech and renderer), result_screen (output), settings, about_licenses, resources (dark QSS), installer/windows/installer.nsi (NSIS).

Manual test: install per-user and per-machine; confirm ten styles; render Arabic text with an installed Arabic SAPI voice; test missing voice failure; import WAV; cancel worker; run --verify-install; inspect 1080x1920/30fps output for speech and procedural SFX only; confirm no music/external images/facial features/network; uninstall and inspect registry/shortcuts.
