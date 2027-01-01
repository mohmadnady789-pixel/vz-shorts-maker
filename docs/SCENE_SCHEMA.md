# Scene Plan JSON contract — Schema v3.1

The local planner emits JSON only. The ScenePlan is the validated contract between the planner and the deterministic renderer. `schema_version` is required and must equal the string `3.1`.

```json
{
  "schema_version": "3.1",
  "style_id": "news_alert",
  "scenes": [
    { "type": "hook", "text": "خبر عاجل: تطور جديد", "emphasis": [], "anim": "pop", "caption": "تطور جديد اليوم", "illustration_id": "breaking_bar" },
    { "type": "card", "text": "التفاصيل الرسمية", "emphasis": [], "anim": "slideUp", "caption": "تابع التفاصيل من مصدرها", "stat": { "value": "01", "label": "تحديث" }, "callout": "المعلومات قابلة للتحديث" },
    { "type": "highlight", "text": "التحقق قبل النشر", "emphasis": [], "anim": "scalePulse", "caption": "تحقق من المصدر والتاريخ", "stat": { "value": 2026, "label": "مثال سنة" } },
    { "type": "cta", "text": "تابع للمزيد", "emphasis": [], "anim": "pulse", "caption": "تابع المصادر الموثوقة", "avatar": { "type": "silhouette" } }
  ]
}
```

## Root properties

| Property | Type | Rule |
|---|---|---|
| `schema_version` | string | Required, exactly `3.1` |
| `style_id` | string | Required, must match selected StylePack |
| `scenes` | array | Required, 2–12 scenes; first hook and final CTA |

## Scene properties

| Property | Type | Rule |
|---|---|---|
| `type` | string | Required: `hook`, `card`, `highlight`, or `cta` |
| `text` | string | Required, non-empty, up to 80 Unicode codepoints |
| `emphasis` | array of strings | Required; empty array allowed |
| `anim` | string | Required: `pop`, `slideUp`, `scalePulse`, or `pulse` |
| `icon` | string | Optional registered procedural symbol |
| `caption` | string | Optional, max 120 Unicode codepoints; rendered inside mandatory caption_box |
| `illustration_id` | string | Optional; must exist in `core/render/illustrations.*` registry |
| `callout` | string | Optional, short text overlay |
| `stat` | object | Optional; `value` must be a string or number, optional short `label` |
| `avatar` | boolean/object | Optional; only a faceless silhouette or geometric type is accepted |

All optional properties are legal on any scene type. Unknown properties are rejected. `illustration_id` values not found in the registry are rejected; facial avatar types are rejected. A caption longer than 120 characters is rejected. Root and scene objects reject undeclared keys.

## Determinism and fallback

For identical StylePack, ScenePlan, fonts, renderer version and FFmpeg build, frame output is deterministic. Render tests compare decoded frame hashes from two independent runs. Procedural SFX is generated from a fixed per-cue seed and parameters; the acceptance suite compares both decoded frame hashes and decoded audio hashes. No external media, random image service, or network service participates in rendering. Model planning may be attempted twice; after two invalid responses the deterministic rule-based planner is used and still validated against the same schema.

The machine-readable contract is `core/schema/scene-plan.schema.json`. Validation is implemented in the shared C++ Core and applies to Desktop, Android and CLI equally.
