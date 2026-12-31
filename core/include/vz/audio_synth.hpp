#pragma once

#include <string>

namespace vz {

enum class SfxType { Whoosh, Click };
enum class SfxPack { Minimal, Subtle };

struct SfxRequest {
    SfxType type = SfxType::Whoosh;
    SfxPack pack = SfxPack::Subtle;
    int sample_rate = 48000;
    int duration_ms = 180;
    int start_offset_ms = 0;
};

// Procedural effects only. Implementations synthesize WAV from code; they do
// not load sample libraries, loops, musical beds, or tonal presets. M1 adds the
// WAV cache keyed by SHA-256(type + normalized parameters).
class AudioSynth {
public:
    virtual ~AudioSynth() = default;
    virtual bool renderSfx(const SfxRequest &request, const std::string &wav_path,
                           std::string *error) = 0;
};

} // namespace vz
