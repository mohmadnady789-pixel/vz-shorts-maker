# Style Pack format — v1.0 consolidated 10-style set

A StylePack is data-only JSON under `styles/`. Each pack selects one trusted, compiled renderer and the shared procedural illustration registry. A style never contains executable code, raw filter expressions, URL values, image paths, audio paths, or downloadable assets.

## Final styles

| ID | Display name | Renderer | Visual direction |
|---|---|---|---|
| `neon_bento` | نيون كروت | `neon_bento_v1` | Neon card grid and compact stats |
| `bold_quote` | اقتباس جريء | `bold_quote_v1` | High-contrast centered quotation |
| `real_estate_fast` | عقاري سريع | `real_estate_fast_v1` | Property facts, price and location cards |
| `explainer_doc` | تفسيري / إنفوجرافيك | `explainer_doc_v1` | Light document/information panels |
| `dark_ui_infographic` | إنفوجرافيك داكن تقني | `dark_ui_infographic_v1` | Dark grid, UI cards and connectors |
| `islamic_reminder` | تذكير إسلامي | `islamic_reminder_v1` | Dark navy, restrained gold geometry and book/mosque silhouettes |
| `news_alert` | أخبار عاجلة | `news_alert_v1` | Black/red alert layout with a persistent top bar |
| `tech_breakdown` | تفكيك تقني | `tech_breakdown_v1` | Dark technical grid, specs and component silhouettes |
| `finance_pulse` | نبض السوق | `finance_pulse_v1` | Green financial panels, candles and trend arrows |
| `learn_steps` | خطوات تعلم | `learn_steps_v1` | Light cards, dark text and numbered steps |

## Required properties

- `id`, `name`, `version=1`, `ratio=9:16`, `fps=30`, and `duration_target_sec=[min,max]`.
- `theme`: `bg`, `bg_alt`, `text`, `accent`, `highlight`, `danger`, `font_family`.
- `layout`: margins, title/body sizes, alignment, and an enabled bottom `caption_box`.
- `rules`: hook type/word limit, card word limit/count range, scene bounds, CTA, emphasis hints.
- `audio`: `mode=voice_with_sfx`, `sfx_allowed=[whoosh,click]`, `sfx_tonal=false`, local `tts_engine=nabra`, voice profile alias `ar_msa_default`, speed, scene gap, and loudness target.
- `assets_policy`: procedural-only; no stills, B-roll, external assets, facial characters, music or tonal SFX.
- `scene_types`: exactly `hook`, `card`, `highlight`, `cta`.
- `renderer`: one of the ten IDs in the table above.

## Layout and caption_box

`caption_box` is mandatory and enabled for every style. It is rendered in every scene, even when the supplied `caption` is omitted (the renderer falls back to that scene's text). The current layout supports a bottom caption box with a validated background color including optional alpha (`#RRGGBBAA`), text color, font size and padding.

`layout.top_bar` is optional. When present it supports `enabled`, `text`, `bg`, `text_color`, `height_px`. `news_alert` requires the top bar text `خبر عاجل`; it stays visible on all scenes. Top-bar strings are text content only, never commands.

## Audio and assets policy

VZ Shorts Maker never generates or mixes music. Generated sound effects are deterministic procedural non-tonal noise cues limited to `whoosh` and `click`. The Windows Desktop default is local Nabra-7M Distill MSA TTS. The FP16 ONNX model and fixed voice pack are downloaded on demand from Settings, verified against pinned SHA-256 hashes, then used offline with the bundled Node.js and ONNX Runtime Web WASM runtime. The one default Nabra voice is not a dialect voice and does not perform voice cloning. Optional SILMA reference-audio experiments remain separate and are not the default voice. See `docs/AUDIO.md` and `LICENSES/TTS_AND_VOICE.md` for model and runtime license details.

No external image/audio asset may be opened by the renderer. All illustrations are drawn from the vector registry. Characters, when explicitly requested, may only be faceless silhouettes or geometric nodes; no eyes, facial features or photorealistic bodies.

The machine-readable StylePack schema is `core/schema/style-pack.schema.json`; runtime validation also enforces no music, no external assets, caption presence, known renderer IDs, supported color ranges, and the exact SFX allowlist.
