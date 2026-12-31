# صوتي — My Voice (Optional, Local Only)

## Product contract

“صوتي” is an optional local voice-profile feature. It is **Off by default** and is not required for any core workflow. The UI must not use the term “cloning”; use “صوتي (My Voice)”.

- No audio, reference recording, embedding, prompt, or generated speech is uploaded. No external TTS API is permitted.
- The user must explicitly confirm ownership or authorization before a profile is persisted. The consent checkbox, Terms acceptance, and disclaimer are required.
- Never create or use a profile from another person's voice without their explicit permission. Never use it for impersonation, deception, fraud, or false attribution.
- Profiles are private to the local OS user and are never shared or synced between users/devices.
- Provide an explicit permanent-delete action for a profile. Delete the complete profile directory and its encryption key; report failures rather than claiming deletion succeeded.
- Feature toggle defaults to Off. Disabling it makes profile selection and inference unavailable without affecting built-in TTS or the rest of the app.

## Consent copy (required)

Checkbox: “أقر بأن الصوت ملكي أو لدي تفويض، وأتحمل مسؤولية الاستخدام.”

Before save, show a plain-language disclaimer: “لا تستخدم صوت شخص آخر دون إذنه. يُحظر استخدام هذه الميزة لانتحال الهوية أو الكذب أو الخداع. أنت مسؤول عن امتلاك الحقوق والحصول على الموافقات اللازمة.”

Consent must be an affirmative user action. A prechecked box, imported `consent=true`, or a profile metadata file alone is not proof of consent. Persist the user's explicit acceptance timestamp and the version/hash of the consent text in addition to the required `consent: true` field.

## Local profile layout

Root: `%LOCALAPPDATA%\\VZShortsMaker\\voice_profiles\\<profile_id>\\`

- `reference.wav`: user-provided 10–30 second recording.
- `embedding.bin` or `prompt.bin`: engine-specific local representation.
- `meta.json`: `id`, `label`, `created_at`, `engine`, `engine_version`, `checkpoint_id`, `checkpoint_sha256`, `consent: true`, `consent_at`, `consent_text_version`.

Use a random, filesystem-safe profile ID. Validate that resolved profile paths remain under the voice_profiles root (no traversal or symlink escape). Store profile data with OS-user-only ACLs and encrypt sensitive profile material at rest using a per-device key protected by the OS credential store. Never log recording content, embeddings, or secrets. Delete the key on profile deletion.

The app must not create, restore, or load a profile if consent is absent, false, malformed, or from an unsupported consent-text version. Metadata validation is necessary but not sufficient: save must only be reachable after the explicit UI consent flow.

## Recording pipeline

1. Record/import 10–30 seconds as WAV, mono, 16kHz or higher.
2. Validate duration, sample rate, channel count, RMS, silence ratio, clipping, and noise floor. Give a specific actionable rejection message.
3. Run local embedding/reference-prompt preparation only.
4. Generate a 3–5 second preview locally.
5. Ask the user to accept/reject the preview. Persist only after acceptance and explicit consent.
6. On use, require `audio.tts_mode = "my_voice"` and `audio.tts_voice = "local_profile:<id>"`.
7. Synthesize each scene to WAV. Cache by SHA-256 of normalized text + profile ID + speed + engine/version/checkpoint identity. Keep cache local and invalidate it when any input/model identity changes.

## Engine and checkpoint policy

Only engines and exact checkpoints with verified MIT or Apache-2.0 terms may be considered. Engine license does not grant rights to a checkpoint, speaker reference, dataset, or bundled sample voice. Record exact repository, immutable version/commit, checkpoint filename, SHA-256, license file URL/copy, source, and any attribution/usage restrictions in `LICENSES/TTS_AND_VOICE.md`.

Candidate list is not an approval:
- SILMA TTS: preferred candidate, subject to verification of exact code, weights, checkpoint and Arabic support.
- CosyVoice / CosyVoice 2: candidate, exact code/weights/checkpoint review required.
- OpenVoice V2: candidate, exact code/weights/checkpoint review and Arabic quality validation required.
- Chatterbox: candidate only if exact checkpoint has an allowed license and Arabic is demonstrated.
- Habibi-TTS: only individually verified Apache-2.0 checkpoints.

Prohibited: XTTS v2 (CPML), F5-TTS non-commercial checkpoints, and any checkpoint without documented license/provenance. Do not bundle or fetch a candidate until its exact artifacts pass review. No claim that a candidate is production-ready until tested.

## Audio schema

When built-in voice is selected, `tts_voice` must be `builtin:ar_msa_default`. When My Voice is selected, it must be `local_profile:<safe-profile-id>` and resolve to a valid, consented local profile.

```json
{
  "audio": {
    "mode": "voice_with_sfx",
    "tts_mode": "builtin",
    "tts_voice": "builtin:ar_msa_default",
    "tts_engine": "silma",
    "tts_speed": 1.0,
    "sfx_allowed": ["whoosh", "click"],
    "sfx_tonal": false,
    "gap_between_scenes_ms": 300,
    "loudness": {"target_lufs": -14, "true_peak_db": -1}
  }
}
```

`tts_engine` is not a license approval. It must match the engine recorded in the validated profile when `tts_mode=my_voice`. The default `tts_mode` is `builtin`; the feature toggle remains Off.

## Required tests / release gates

- Reject profile save/load if `consent` is missing or not exactly true.
- Reject unknown engine, unsupported checkpoint, hash mismatch, unsafe ID, path traversal, symlink escape, malformed metadata, and mismatched engine identity.
- Delete profile directory and encryption key; verify no profile files remain and report filesystem errors.
- My Voice output WAV duration, sample rate, channel layout, FFprobe validity, LUFS and true peak.
- Determinism: same normalized text + profile + speed + exact engine/checkpoint produces identical pre-encoding PCM, where the selected engine supports deterministic inference.
- Network monitor/firewall test during enrollment, preview, synthesis, cache read/write, and deletion: zero outbound connections.
- Full application workflow with My Voice disabled.
- Test built-in voice still works when My Voice is disabled.
- No music track or music engine is permitted.

## Current implementation status

This document defines the feature contract. The repository currently has no local voice-profile store, enrollment UI, embedding runtime, encrypted storage, network-monitor integration, or My Voice synthesis implementation. Those are not complete and must not be represented as shipped. Implement behind an opt-in feature flag on `feature/m1-voice-cloning`; keep built-in voice and core rendering independent.
