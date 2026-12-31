# Android native build notes

Android uses Kotlin/Compose and a JNI bridge to the shared `core/` sources. The first ABI target is arm64-v8a; expand only after NDK/FFmpeg/llama.cpp/Piper compatibility tests. The current screen and JNI bridge are bootstrap placeholders. M4 must add storage permission handling, MediaStore export, local model storage, native crash reporting, and the actual Create flow without a timeline.
