# Licensing and integrity

The VZ Shorts Maker source is proprietary to VZID. Third-party source, runtime components, fonts and model weights remain under their own licenses; see `LICENSES/THIRD_PARTY_NOTICES.md`.

## Offline license

The client receives a signed license claim containing `license_id`, `hwid_hash`, `plan`, `issued_at`, `expires_at`, `features`, and an Ed25519 signature. The embedded public key verifies the signature. The private signing key stays in a restricted Cloudflare Worker secret or offline company signing environment; it is never committed or bundled in a client.

A license check validates signature, expiration, product features, and the local device binding. Failure should explain the reason and preserve access to any explicitly designated free/local fallback features.

## Model protection

`.vzmodel` is AES-256-GCM encrypted and has a signed manifest and SHA-256 hash. The update package is signed and hash-checked before install. Do not hardcode secrets into source or binaries. A determined owner of a device may still inspect files and process memory; treat encryption as access control and tamper resistance, not perfect anti-copy protection.

## Legal release gate

Before commercial release, review exact versions and license texts for Qwen model weights, llama.cpp, the selected TTS engine and Arabic voice, FFmpeg build configuration/codecs, and Cairo/Tajawal/Noto Arabic fonts. Also review the proprietary EULA, privacy policy, consumer rules, and model-weight redistribution terms. M0 is not a commercial release.

### Selected local TTS engine — SILMA v1

SILMA TTS v1 is the selected local Arabic TTS integration target. It requires a local reference recording and matching transcript; it is not an unconditioned built-in speaker. The recording must have documented speaker authorization and commercial-use rights before distribution. Exact engine commit, model-weight hashes, package notices and reference-voice rights remain release gates; the model license does not grant rights to the speaker's voice. No music is permitted; only local speech and procedural non-tonal whoosh/click SFX are allowed.

## SILMA TTS v1 — reviewed upstream terms, local reference-voice gate

The upstream SILMA TTS v1 repository currently identifies source code as MIT and model weights as Apache-2.0. Its README separately says the default reference voice is for demonstration only and must not be used commercially; a commercial reference voice file is offered subject to its own permitted reference-only use, or another speaker recording may be used only with appropriate rights. These terms are distinct: the model-weight license does not grant rights to a speaker's voice recording. VZID must pin the exact SILMA release/commit and weight hashes, retain the upstream notices, and secure consent/rights for any reference recording before commercial distribution. No reference WAV is bundled in this repository. See `LICENSES/TTS_AND_VOICE.md` and the upstream SILMA repository.
