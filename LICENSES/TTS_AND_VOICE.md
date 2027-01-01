# SILMA TTS v1 and local voice reference — license register

## Engine and model weights

| Component | Upstream status | VZID release treatment |
|---|---|---|
| SILMA TTS v1 source code | MIT, as stated by the upstream repository | Pin exact commit/release; retain MIT notice and third-party notices |
| SILMA TTS v1 model weights | Apache-2.0, as stated by the upstream repository | Pin exact model files and SHA-256; include Apache-2.0 text and notices |
| Default reference audio in upstream examples | Explicitly demo-only / non-commercial | Prohibited in commercial VZID output |
| Commercial SILMA reference voice sample | Upstream README permits reference-only use for commercial SILMA v1 use cases; all other uses prohibited | Not bundled. Verify current terms and retain the exact source notice if selected |
| User-owned / licensed speaker reference | Rights depend on speaker and recording authorization | Require explicit documented consent and a verified license/right of use; local-only processing |

Upstream references:
- https://github.com/SILMA-AI/silma-tts
- https://huggingface.co/silma-ai/silma-tts
- https://pypi.org/project/silma-tts/

The upstream Python API uses `SilmaTTS().infer(ref_file, ref_text, gen_text, file_wave, seed, speed)`. SILMA v1 is therefore reference-audio-conditioned; it does not provide a generic unconditioned speaker alias named `ar_msa_default`. In VZ StylePacks, `ar_msa_default` is a configured profile alias whose reference file must be installed locally and licensed. It is not a bundled or silently substituted voice.

## Offline and asset policy

- `tools/tts/silma_local.py` requires a local reference WAV/FLAC/OGG and local model installation/cache.
- Hugging Face offline environment flags are forced, and Python socket connection methods are blocked before loading SILMA.
- No image, voice sample, music, or SFX file is bundled by the StylePack amendment.
- The renderer synthesizes whoosh/click from filtered noise and uses procedural vector illustrations.
- The normal render command fails if speech audio is not supplied; `--sfx-preview` is a test-only exception clearly marked in MP4 metadata.

## Release checklist

Before commercial release, pin the exact SILMA package version, repository commit, weights and their SHA-256 values; include MIT and Apache notices; verify every dependency; secure a commercial/consented reference voice; record the transcript, speaker authorization, voice file hash and reviewer; test Arabic pronunciation and loudness on supported Windows hardware; and keep all inference local. This document is a review record, not a blanket approval of every voice file or future SILMA release.


## Windows built-in speech (Desktop Lite)

The Windows desktop shell may use System.Speech/SAPI only when the end user has an Arabic voice installed in Windows. VZ Shorts Maker does not redistribute Windows voice binaries or recordings; the voice package remains part of the user's Windows installation and is governed by the applicable Microsoft/Windows terms. No network API or automatic voice download is used. The app must not imply that every Windows installation includes an Arabic voice.
