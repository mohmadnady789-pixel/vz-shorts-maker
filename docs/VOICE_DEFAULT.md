# Default Arabic voice decision

The Windows Desktop default voice is Nabra-7M Distill (FP16 ONNX), an Arabic MSA voice model. It is not tied to Windows speech packs. The application downloads the model only after the user presses the download button in Settings; the model and voice pack are pinned to a Hugging Face revision and checked against SHA-256 before atomic installation. After download, inference runs locally through the bundled Node.js + ONNX Runtime Web WASM backend. Text, audio and projects are not sent to a remote TTS service.

The model is approximately 16 MB (FP16) plus a small voice pack. It provides one fixed MSA voice; it does not offer Egyptian/Levantine/Iraqi/Gulf voices or voice cloning. Diacritics (tashkeel) improve Arabic pronunciation. The app never downloads models silently. Model files are kept in the user's application-data directory and survive ordinary program updates. Users can remove the model from Settings.

The original Nabra implementation is distributed with its Apache-2.0 license and third-party notices. Its implementation includes eSpeak NG / phonemizer-derived components under GPL terms; the installer includes corresponding source archives and the notices. ONNX Runtime Web is MIT-licensed. See LICENSES/TTS_AND_VOICE.md and the bundled tts-runtime/licenses folder.

Windows SAPI is not used. An optional WAV file remains available. My Voice / voice cloning stays disabled and is not represented as a finished feature.

Egyptian, Iraqi and other dialect engines are extension targets, not enabled or bundled until each exact checkpoint, model data rights, redistribution terms and supported runtime have been reviewed.
