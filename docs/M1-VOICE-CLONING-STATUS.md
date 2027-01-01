# M1 Optional My Voice — implementation status

Branch target: `feature/m1-voice-cloning` (M1 work is also exercised by the consolidated styles package).

## Completed foundations
- Product/security/consent contract, privacy and terms updates.
- Strict metadata validator for explicit consent, safe profile IDs, engine allowlist and path confinement.
- Six metadata validation tests.
- Offline SILMA v1 adapter using a local reference recording and its transcript; HF/Transformers offline flags are forced and Python socket connection attempts are blocked.
- Per-scene synthesis uses deterministic seeds derived from scene index and text.
- Scene audio is aligned to equal scene segments with the configured gap and an exact target duration. A scene that cannot fit is rejected instead of spilling into the next caption.
- Alignment unit tests cover exact duration, scene gap and overlong speech rejection.

## Not complete / release blockers
- SILMA package and model weights are not installed in this validation environment; end-to-end inference has not been run.
- No user-authorized, rights-cleared local reference voice and transcript were supplied. SILMA is reference-audio-conditioned; the demo speaker recording in the upstream project is not treated as a commercially redistributable default.
- Audio capture/import, quality analysis and final local profile creation remain incomplete.
- Encrypted profile storage, OS key protection, secure deletion and network/firewall runtime proof remain incomplete.
- Desktop/mobile “صوتي” tab, consent checkbox, profile list and delete controls remain incomplete.
- A personalized-voice MP4 artifact has not been produced.

## Current verification
- CMake Release configure/build: passed.
- CTest: 6/6 passed, including core schema/style checks, CLI smoke, 10-style validation, evaluation harness, no-external-assets/network policy and SILMA alignment.
- `python tests/test_voice_profile_validator.py`: 6/6 passed.
- `python -m py_compile` for the SILMA adapter and Python tests: passed.
- Ten-style SFX-only visual/encoding acceptance is recorded separately in `acceptance_artifacts/styles-acceptance-results.json`. Those files are visual previews only; they are not evidence of Arabic TTS output.
- Qt Desktop build could not be validated here because Qt development packages are not installed.

This is a tested local adapter and consent foundation, not a completed My Voice feature. Do not claim voice cloning is operational until an approved SILMA installation, a rights-cleared reference recording, encrypted profile lifecycle, native UI and an actual synthesized MP4 pass the full release gates.
