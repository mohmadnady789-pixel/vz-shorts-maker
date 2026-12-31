# Licensing and integrity

The VZ Shorts Maker source is proprietary to VZID. Third-party source, runtime components, fonts and model weights remain under their own licenses; see `LICENSES/THIRD_PARTY_NOTICES.md`.

## Offline license

The client receives a signed license claim containing `license_id`, `hwid_hash`, `plan`, `issued_at`, `expires_at`, `features`, and an Ed25519 signature. The embedded public key verifies the signature. The private signing key stays in a restricted Cloudflare Worker secret or offline company signing environment; it is never committed or bundled in a client.

A license check validates signature, expiration, product features, and the local device binding. Failure should explain the reason and preserve access to any explicitly designated free/local fallback features.

## Model protection

`.vzmodel` is AES-256-GCM encrypted and has a signed manifest and SHA-256 hash. The update package is signed and hash-checked before install. Do not hardcode secrets into source or binaries. A determined owner of a device may still inspect files and process memory; treat encryption as access control and tamper resistance, not perfect anti-copy protection.

## Legal release gate

Before commercial release, review exact versions and license texts for Qwen model weights, llama.cpp, the selected TTS engine and Arabic voice, FFmpeg build configuration/codecs, and Cairo/Tajawal/Noto Arabic fonts. Also review the proprietary EULA, privacy policy, consumer rules, and model-weight redistribution terms. M0 is not a commercial release.

### Mandatory local TTS decision before M1

No TTS engine or Arabic voice is selected for distribution yet. The archived `rhasspy/piper` repository and its maintained successor have different licensing histories, and each voice has its own training-data licensing/provenance. Do not integrate or distribute a TTS engine/Arabic voice in a proprietary VZID build until VZID reviews the exact engine commit, voice file, and commercial terms. If no acceptable route is found, M1 must ship the `ITtsEngine` interface with a clearly identified Stub and remain usable without TTS. No GPL-3.0 component may enter the commercial build without written owner approval. See `docs/AUDIO.md` and `LICENSES/THIRD_PARTY_NOTICES.md`.

The audio product rule is No Music: only local voice and procedural SFX are permitted.
