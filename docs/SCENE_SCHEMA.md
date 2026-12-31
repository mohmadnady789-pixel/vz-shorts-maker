# Scene Plan JSON contract

The local model emits JSON only: no Markdown, explanation, code fences, or leading/trailing text. This object is the contract between the planner and renderer.

```json
{
  "style_id": "neon_bento",
  "scenes": [
    { "type": "hook", "text": "ابدأ من هنا", "emphasis": [], "anim": "pop" },
    { "type": "card", "text": "خطوة واضحة ومباشرة", "emphasis": ["واضحة"], "icon": "spark", "anim": "slideUp" },
    { "type": "cta", "text": "تابعنا للمزيد", "emphasis": [], "anim": "pulse" }
  ]
}
```

## Root properties

| Property | Type | Rule |
|---|---|---|
| `style_id` | string | Required, non-empty, must match selected style ID |
| `scenes` | array | Required, 2–12 items |

The machine-readable contract is `core/schema/scene-plan.schema.json`. `additionalProperties` is false at root and on every scene.

## Scene properties

| Property | Type | Rule |
|---|---|---|
| `type` | string | Required: `hook`, `card`, `highlight`, or `cta` |
| `text` | string | Required, non-empty, maximum 80 Unicode characters |
| `emphasis` | array of strings | Required; empty array is allowed |
| `icon` | string | Optional, non-empty when present |
| `anim` | string | Required: `pop`, `slideUp`, `scalePulse`, or `pulse` |

Any parse/schema error rejects the entire model response. The model is attempted at most twice. After two invalid/missing responses, the deterministic Rule-Based splitter creates a fallback plan. The fallback output is passed through the same validator before rendering.

## Safety constraints

- Text is content only; never evaluate it as an expression or code.
- `icon` is treated as an opaque symbolic ID; the renderer may draw only known bundled icons and must ignore unknown IDs. It is never a path or URL.
- `anim` and `type` select known renderer behaviors.
- No untrusted paths, font names, FFmpeg filters, commands, or raw HTML are accepted from model JSON.
- A plan must match the selected Style Pack ID.
