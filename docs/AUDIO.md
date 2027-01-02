# Audio Policy — Nabra Arabic TTS, No Music + Non-tonal SFX

**Permanent owner rule: no music.** VZ Shorts Maker never generates, bundles, synthesizes, downloads or mixes music. The permitted mix is local Arabic TTS plus procedural non-tonal `whoosh` and `click` SFX only. No other effect family or tonal cue is accepted.

## Per-style contract

Each of the ten StylePacks declares:

```json
{
  "audio": {
    "mode": "voice_with_sfx",
    "sfx_allowed": ["whoosh", "click"],
    "sfx_tonal": false,
    "gap_between_scenes_ms": 300,
    "tts_engine": "nabra",
    "tts_voice": "ar_msa_default",
    "tts_speed": 1.0,
    "loudness": { "target_lufs": -14, "true_peak_db": -1 }
  }
}
```

SFX are synthesized from filtered noise and short envelopes at scene changes. Each cue uses a deterministic seed derived from its cue index and type, so identical plans reproduce the same decoded SFX samples. No external samples are used. The output is one AAC stereo 48kHz track after mixing, loudness normalization (target -14 LUFS ±1) and a limiter with true peak at or below -1 dBTP.

## Default local Nabra-7M Distill engine

The Windows Desktop default is Nabra-7M Distill in FP16 ONNX format (Arabic MSA, one fixed voice, no voice cloning). The user explicitly downloads the model and voice pack from Settings; both are pinned to an immutable Hugging Face revision and verified by SHA-256 before they are atomically saved to the user-data directory. The model is not bundled inside the Setup EXE and it is preserved across program updates. The bundled Node.js adapter loads ONNX Runtime Web with the WASM CPU backend, uses a loopback-only temporary asset server, blocks all remote fetches during synthesis, creates one speech clip per ScenePlan scene, and aligns those clips to the video duration with a configurable silence gap. The resulting WAV is mono 24kHz and is mixed by the existing FFmpeg renderer with the permitted procedural SFX. The adapter validates model hashes, rejects speech that does not fit its scene, and validates the resulting WAV header/duration.

Nabra is a single MSA voice, not an Egyptian/Levantine/Iraqi/Gulf dialect pack. Diacritics improve pronunciation. The model weights declare Apache-2.0, but the Nabra runtime has separate third-party components, including eSpeak NG/phonemizer-derived code under GPL-3.0-or-later and ONNX Runtime Web under MIT. The exact third-party notices and source archives are included with the runtime. Do not describe the entire runtime as Apache-only. See `LICENSES/TTS_AND_VOICE.md`.

## Optional SILMA v1 local adapter

The repository contains an offline adapter at `tools/tts/silma_local.py`. It uses the public `silma_tts.api.SilmaTTS` Python API and passes each scene's text, a deterministic seed, speed, a local reference recording and its transcript. It places each scene's speech at the start of that scene's fixed video segment, pads the remainder with silence (including the configured scene gap), and writes a WAV whose sample count exactly matches the target video duration. If speech cannot fit within its own scene, synthesis stops with a clear error instead of drifting into the next caption. It sets Hugging Face offline flags and blocks Python socket connections before importing SILMA. No remote TTS API is called.

Important technical limitation: SILMA v1 is reference-audio-conditioned (voice cloning), not a generic speaker selector with an embedded commercial Arabic default voice. `ar_msa_default` is the VZ style-profile alias; a real local reference WAV and its exact transcript are still required by the current adapter. Use `--voice-reference PATH --voice-reference-text TEXT` with an authorized, locally stored recording, or pass an already generated WAV with `--voice-wav PATH`. The engine and weights must already be installed/cached on the device. Missing speech audio is a hard error for production renders; `--sfx-preview` is an explicit test-only path and does not claim to contain TTS.

No reference voice WAV is bundled. The default example voice referenced by the upstream SILMA repository is marked demo-only/non-commercial; do not use it in commercial VZID work. For any reference audio, record speaker consent and verify the exact voice-file rights. See `LICENSES/TTS_AND_VOICE.md`.

## Output validation

The acceptance suite uses FFprobe to assert 1080×1920 H.264 at 30fps, a single AAC 48kHz stereo track, duration 15–25 seconds, and decoded-output EBU R128 integrated loudness/true-peak measurements. It also checks visible captions and deterministic decoded-frame and decoded-audio SHA-256 values across two independently rendered files. The Windows desktop speech gate is the real Nabra offline synthesis test in the Desktop Qt workflow; it must generate a valid Arabic WAV from the pinned model before packaging. SILMA remains an optional reference-audio-conditioned candidate and is not the default desktop voice. SFX-only preview artifacts are clearly marked as previews and are not evidence that Arabic speech is integrated.
