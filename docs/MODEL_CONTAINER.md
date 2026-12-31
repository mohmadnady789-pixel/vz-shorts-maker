# Model and update containers

No model weights are stored in Git. Model assets are fetched by a developer-controlled preparation script or delivered as verified update packages.

## `.vzmodel`

Logical layout: fixed magic/version header + metadata length + manifest + AES-256-GCM nonce/tag + encrypted GGUF payload. The manifest identifies model ID, base model, quantization, model version, payload SHA-256, expected runtime compatibility, and signer. Signature validation occurs before decryption or load.

The project specification proposes HKDF-SHA256 using the license ID and device HWID hash. This binds a package to a license/device, but identifiers alone are not a strong secret. Before M3 release, the implementation must also evaluate a device-protected random secret (Windows DPAPI / Android Keystore) so a copied public identifier pair does not become a universal decryption key. Do not claim that encryption prevents reverse engineering of a client-controlled device.

## `.vzpack`

Contains one model or adapter update plus a signed `manifest.json`:

- `model_id`, `version`, `base_model`, `sha256`, `eval_score`, `changelog`, `min_app_version`, `signature`.
- Verify signature and SHA-256 before staging.
- Install atomically; preserve the last known-good model and roll back on any integrity/load failure.
- Display current/previous versions, changelog, and evaluation scores in Update Center.

No model update should silently install. The app checks at most once per 24 hours and explains the change before download/install.
