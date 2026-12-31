# TTS and local voice profile license register

**Status: no engine or checkpoint is approved for distribution yet.** The table records candidates only. Do not infer checkpoint or voice rights from the engine's repository license.

| Candidate | Engine license to verify | Checkpoint / Arabic / commercial gate | Status |
|---|---|---|---|
| SILMA TTS | Verify exact pinned repository revision; project materials indicate Apache-2.0 model weights and MIT code, but confirm the exact artifacts. | Verify Arabic voice path, checkpoint identity/hash, reference audio rights, and model card terms. | Preferred candidate; not approved/bundled |
| CosyVoice / CosyVoice 2 | Verify exact version and Apache-2.0 license at pinned revision. | Verify each model checkpoint and Arabic quality/rights independently. | Candidate only |
| OpenVoice V2 | Verify exact V2 revision and MIT license. | Verify checkpoint terms and Arabic output quality. | Candidate only |
| Chatterbox | Verify exact code revision and MIT terms. | Use only if the exact checkpoint has approved terms and Arabic is demonstrated. | Candidate only |
| Habibi-TTS | Per-checkpoint verification required. | Apache-2.0 checkpoint only; record exact file and hash. | Candidate only |

## Required evidence for each approved artifact

Before inclusion, add one row per exact engine and checkpoint with:
- Project/repository URL and immutable commit or release tag.
- Engine version and checkpoint filename.
- SHA-256 of the exact downloaded checkpoint.
- Exact license identifier and a checked-in copy of the license text.
- Model card/source URL and training-data / voice provenance.
- Commercial use and redistribution permission, attribution requirements, and any restrictions.
- Arabic evaluation result and tested runtime/hardware.
- Date and reviewer of the licensing decision.

## Prohibited candidates

- XTTS v2 under CPML.
- F5-TTS checkpoints carrying CC-BY-NC or other non-commercial restrictions.
- Any checkpoint, voice, sample, or dataset with missing/unclear provenance or license.

No exact artifact has yet been pinned, downloaded, tested, or approved in this repository. Consequently this file is a release gate, not evidence of implementation or legal clearance.
