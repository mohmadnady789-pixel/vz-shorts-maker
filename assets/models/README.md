# Model artifacts

Model weights are intentionally not stored in Git. M1 model-fetch tooling will download pinned Qwen GGUF and vision assets to a local cache after recording the exact source, revision, checksum, and license notices. Never commit `.gguf`, `.onnx`, `.bin`, `.vzmodel`, or private signing material.
