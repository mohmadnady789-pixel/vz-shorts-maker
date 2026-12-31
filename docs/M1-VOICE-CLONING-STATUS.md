# M1 Optional My Voice — implementation status

Branch: `feature/m1-voice-cloning`

## Completed in this change
- Added the full product/security/consent contract in `docs/VOICE_CLONING.md`.
- Added Amendment 6 to `docs/MASTER_SPEC.md`.
- Updated audio/privacy/terms/README and About copy.
- Added `LICENSES/TTS_AND_VOICE.md` with a strict per-artifact licensing gate.
- Added a metadata validator that rejects missing/false consent, unsafe IDs, mismatched IDs, and engines outside the candidate allowlist.
- Added six Python unit tests and a CI step for those tests.

## Not implemented yet
- Audio capture/import and quality analysis.
- SILMA/CosyVoice/OpenVoice inference integration and exact approved checkpoint.
- Embedding/prompt generation and local preview.
- Encrypted profile storage, OS key protection, and secure deletion.
- ScenePlan audio schema/runtime integration and per-scene TTS cache.
- Network monitor/firewall integration test.
- Desktop/mobile “صوتي” tab, consent checkbox, profile list and delete controls.
- Final WAV/FFprobe/loudness and deterministic PCM integration tests.
- A personalized-voice MP4 Artifact.

## Local verification
- `cmake -S . -B build-amendment6 -DCMAKE_BUILD_TYPE=Release`: passed.
- `cmake --build build-amendment6 --config Release --parallel 2`: passed.
- `ctest --test-dir build-amendment6 -C Release --output-on-failure`: passed (1 CTest target).
- `python tests/test_voice_profile_validator.py`: passed (6 tests).
- No Windows CI or GitHub Actions run has been executed from this environment.

This change is a tested specification/metadata-validation foundation, not a completed voice-cloning feature. Do not publish a personalized-voice demo or claim local voice cloning is operational until all outstanding gates pass.
