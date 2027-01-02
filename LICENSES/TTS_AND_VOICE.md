# Arabic TTS model and runtime license register

## Nabra-7M Distill ONNX model

- Model: https://huggingface.co/oddadmix/Nabra-7M-Distill-ONNX
- Model family: Nabra-7M-Distill, Arabic Modern Standard Arabic (MSA), fixed voice embedding.
- Model license declared upstream: Apache-2.0.
- Pinned source revision: 6e3e5475e92ca98371b7d7f4ef977811ed5a82bd.
- FP16 ONNX SHA-256: cafb38ee0d39629c1e228fd7f120bb8dbec896342880f3ac8318cfc10e3f19ff.
- Voice pack SHA-256: 129d447a7c9bdce1d5b6cb5ecb789bbfd9f427b7775131a97dfa5638583b3b92.
- Both files are downloaded only after an explicit user action and validated before installation. No reference voice or voice-cloning sample is used.

## Runtime

- Nabra TTS JavaScript package: https://github.com/oddadmix/nabra-tts — Apache-2.0 package license.
- ONNX Runtime Web: https://github.com/microsoft/onnxruntime — MIT.
- Node.js portable runtime: https://nodejs.org — Node.js license and notices are included in the installer.
- Third-party notices from the exact Nabra package and source archives are included in tts-runtime/licenses.

Important: the upstream Nabra package's third-party notice identifies embedded eSpeak NG 1.52.0 and phonemizer-derived code under GPL-3.0-or-later, in addition to its Apache-2.0 and MIT components. The VZ desktop package therefore includes the package's full third-party notice and corresponding source archives for the Nabra source and eSpeak NG 1.52.0 in tts-runtime/licenses. Review those files before redistributing a modified runtime; the Apache label on the model does not relicense embedded GPL components.

## Usage limits

Nabra-7M Distill currently provides one fixed MSA voice. It is not Egyptian or another dialect checkpoint and it does not clone a user's voice. Diacritics improve pronunciation. Dialect checkpoints are not enabled until the exact weights, dataset rights, model card terms, package dependencies and redistribution requirements are individually checked.

## Previous SILMA integration candidate

SILMA TTS v1 remains a separate optional adapter under tools/tts/silma_local.py. It is reference-audio-conditioned and is not the desktop default. No upstream demo reference recording is bundled. Any reference audio must be locally supplied by a speaker with documented consent and commercial usage rights.
