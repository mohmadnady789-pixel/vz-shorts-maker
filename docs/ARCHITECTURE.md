# Architecture — VZ Shorts Maker

## Product boundary

The application is a **style-based vertical Shorts generator**, not a video editor. The user selects one style, enters a title and description, presses Create, and receives an MP4. No timeline, manual trimming, clip assembly, keyframe editor, or general-purpose editor workspace is in scope.

## Shared Core

`core/` is the only source of truth for platform-independent product logic:

1. `ScenePlan`: strict typed representation of model/fallback output.
2. `StylePack`: validated data-only presentation and voice/SFX rules.
3. `ModelRunner`: local llama.cpp adapter, added in M1.
4. `ITtsEngine`: local Arabic TTS abstraction, with a safe Stub until engine and voice licensing are approved.
5. `AudioSynth`: procedural SFX only; no music generation, music assets, ducking, or sidechain.
6. `Renderer`: produces a 9:16 composition from a validated plan.
7. `License`: Ed25519 signature + local HWID validation, M3.
8. `CloudClient`: optional updates and explicit-consent JSON upload only.

No shared Core code may call an external AI-generation API. A missing model or missing internet must not block deterministic fallback and local render paths.

## Audio product rule

The application outputs voice plus clean procedural SFX only. It never generates, includes, or mixes music. Users can add licensed/trending music themselves in the publishing platform after export. The StylePack audio contract is `{ mode, sfx_pack, gap_between_scenes_ms }`, defaulting to `voice_with_sfx`, `subtle`, and `250`. See `docs/AUDIO.md`.

## Platform adapters

- **Windows Desktop:** Qt Widgets for a compact style gallery/form/progress/export flow. QPainter draws scene layouts. FFmpeg performs local encoding. The desktop UI must not introduce a timeline. The About area displays `No Music — Voice + Clean SFX Only.`
- **Android:** Kotlin/Compose presents the same user flow. JNI exposes the shared Core. Canvas/Skia renders platform scenes and FFmpeg mobile encodes the final MP4. Android-specific storage/permissions stay outside shared logic.

## Scene pipeline

`Style selection + title + description`
→ local Qwen prompt with strict JSON-only output (M1)
→ parse JSON
→ reject unknown fields and invalid types
→ validate 2–12 scenes, text limits and allowed enums
→ if model output fails twice, create Rule-Based fallback
→ validate again
→ compose scene graphics by style renderer
→ local TTS voice segments (or explicit Stub if licensing is unresolved)
→ optional procedural SFX WAVs at scene/card events
→ concatenate voice with configured scene gaps; mix voice + SFX only
→ loudnorm `I=-14 LUFS`, `TP=-1 dBTP` or lower
→ FFmpeg MP4 (1080x1920, 30fps, production H.264/AAC)
→ verify with FFprobe. No music source or music stream is added.

The model plans scenes; it does not run arbitrary code. Renderer IDs choose trusted application code, never dynamically evaluate model output.

## M0 implementation

M0 ships a portable C++17 JSON parser, strict ScenePlan validation, StylePack validation, deterministic fallback planning, and a CLI proof of the 9:16 FFmpeg path. The current CLI has procedural SFX only; Arabic TTS and the final voice-plus-SFX mix are M1. The desktop and Android shell directories are scaffolds, not complete user interfaces.

## Performance target

The final acceptance target is a valid MP4 in 60 seconds or less on a medium device. This is a goal to benchmark, not a current guarantee. Duration, model latency, TTS generation, device CPU, and encoder availability must be measured independently.

## Existing VZ project reuse

The previous VZ Editor project contributes only the proven concept of procedural 2D composition and FFmpeg-backed MP4 rendering. Its timeline/editor widgets, media-library workflow, project editing model, and editing-specific UI are intentionally excluded.
