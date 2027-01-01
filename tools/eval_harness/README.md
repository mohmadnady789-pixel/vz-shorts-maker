# Deterministic Style Evaluation Harness

`cases.jsonl` contains at least one offline planning case for every one of the ten v1 styles. Run:

```bash
python tools/eval_harness/evaluate.py . build-styles/vz-shorts
python tests/styles_acceptance.py build-styles/style-artifacts
python tests/no_external_assets.py
```

The eval harness proves StylePack acceptance and deterministic rule-based fallback planning; it does not claim that a generative model was used. The acceptance renderer produces clearly labeled SFX-only test previews unless a locally installed, licensed SILMA speaker reference is supplied. Production TTS acceptance requires the reference WAV and model weights to be present locally and never downloads audio/model assets at render time.
