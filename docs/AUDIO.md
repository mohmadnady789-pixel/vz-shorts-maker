# Audio Policy — No Music

**VZ Shorts Maker — No Music. Voice + Clean SFX Only.**

VZ Shorts Maker does not generate, bundle, synthesize, or mix music. This is a permanent product rule for M1–M6 and later versions unless the VZID owner issues a new written decision. The application produces only a spoken voice track and optional procedural sound effects (SFX). Users may add music themselves in TikTok, Instagram Reels, or YouTube at publish time; that action is outside VZ Shorts Maker.

## StylePack contract

```json
{
  "audio": {
    "mode": "voice_with_sfx",
    "sfx_pack": "subtle",
    "gap_between_scenes_ms": 250
  }
}
```

- `mode`: `voice_only` or `voice_with_sfx`.
- `sfx_pack`: `minimal` or `subtle`.
- `gap_between_scenes_ms`: default 250ms.
- Default values: `voice_with_sfx`, `subtle`, and `250`.
- Legacy fields such as `music_preset`, `duck_db`, and all music/sidechain parameters are invalid.

## Procedural SFX

SFX are synthesized in code; no external sample library or music loop is used.

- `whoosh`: band-passed noise with a fast amplitude envelope, used at scene transitions.
- `click` / `tick`: a 5–15ms noise impulse without a tonal layer, used for card-in cues.
- `impact`, `riser`, and `pop` are optional future effects and remain disabled by default.
- Each generated effect is stored as WAV in a local cache keyed by SHA-256 of the effect type and normalized parameters (`hash(type + params)`). M1 implements this cache.

## Voice and final output mix (M1)

The final audio contains one combined output track made only from the TTS voice and optional SFX. SFX must not obscure speech. After mixing, run FFmpeg loudness normalization at `I=-14 LUFS` and `TP=-1 dBTP` (or lower), with a true-peak limiter and no clipping. AAC output is 128–160kbps, stereo, 48kHz. Scene voice segments are concatenated with the StylePack gap. There is no background music input, ducking, or sidechain compressor.

Conceptual FFmpeg graph:

```text
voice scene WAVs -> concat with 250ms scene gaps ----+
                                                    +-> amix -> loudnorm I=-14 TP=-1 -> AAC 48kHz stereo
procedural SFX WAVs -> adelay at scene/card events --+
```

## Current M0 behavior

M0 has not yet integrated a licensed Arabic TTS engine. Its CLI proof therefore contains procedural SFX only (or no audio in `voice_only` mode); it contains no music. M1 adds the local TTS interface, approved voice/runtime route, effect WAV cache, and the voice-plus-SFX final mix. No TTS engine or voice is silently substituted.

## Licensing gate

The selected local TTS engine and exact Arabic voice must have reviewed commercial redistribution/use terms before bundling. A generic interface/Stub is acceptable while the license decision is unresolved. GPL-3.0 components are not integrated into the proprietary VZID distribution without written owner approval.


## Optional “صوتي” (My Voice)

The optional local profile feature is specified in `docs/VOICE_CLONING.md`. It is Off by default and never required for normal use. It uses only a locally installed, individually approved engine/checkpoint; no voice or profile data is sent to any server. User interface wording is “صوتي” / “My Voice”, not “cloning”.

For built-in voice use `tts_mode=builtin` and `tts_voice=builtin:ar_msa_default`. For a consented local profile use `tts_mode=my_voice` and `tts_voice=local_profile:<id>`. A missing/invalid profile or absent consent is a hard error; never silently substitute another voice. Scene WAV cache identity includes normalized text, profile ID, speed, and exact engine/version/checkpoint. My Voice is disabled by default. See `docs/VOICE_CLONING.md` for enrollment, deletion, encryption, ethical warnings and acceptance tests.
