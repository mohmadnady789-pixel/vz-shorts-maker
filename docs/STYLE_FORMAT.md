# Style Pack format

A style is a JSON data file under `styles/`. Adding or tuning a style must not require a new Core renderer. A `renderer` ID selects an already compiled, trusted composition template. New renderer code requires a separate reviewed Core change.

Required fields:

- `id`, `name`, `version`, `ratio` (`9:16`), `fps` (`30`), `duration_target_sec` (`[min,max]`).
- `theme`: background/text/accent/highlight `#RRGGBB` colors and font family ID.
- `rules`: hook/card word limits, card count range, default CTA, and emphasis hints.
- `audio`: exactly `mode`, `sfx_pack`, and `gap_between_scenes_ms`; there are no music or sidechain controls.
- `renderer`: stable identifier known to the application.

Audio fields:

```json
{
  "audio": {
    "mode": "voice_with_sfx",
    "sfx_pack": "subtle",
    "gap_between_scenes_ms": 250
  }
}
```

- `mode`: `voice_only` disables generated effects; `voice_with_sfx` enables procedural transition and card-in effects.
- `sfx_pack`: `minimal` or `subtle`; default is `subtle`.
- `gap_between_scenes_ms`: integer from 0 to 2000; default is 250ms and is applied between concatenated voice segments.
- Defaults: `voice_with_sfx`, `subtle`, `250`. All three fields are explicit in shipped style files. Unknown audio properties, including legacy music keys, are rejected.

The app generates Arabic voice (when a commercially acceptable local TTS engine/voice is approved) and optional procedural SFX only. It does not create music. Users who want a music bed can add it themselves in TikTok, Instagram Reels, or YouTube during publishing.

The style pack may express design decisions; it must never contain executable code or user-provided remote asset URLs. Font family IDs resolve only to licensed, installed/bundled fonts. The style validator rejects malformed colors, invalid duration ranges, unsupported ratio/FPS values, invalid audio modes, and unsupported audio keys.

Initial packs: `neon_bento`, `bold_quote`, and `real_estate_fast`.
