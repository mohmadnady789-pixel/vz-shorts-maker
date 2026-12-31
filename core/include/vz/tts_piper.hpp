#pragma once
#include <string>

namespace vz {
struct SpeechOutput { std::string wav_path; double duration_seconds = 0.0; };

// M1: local Piper process/runtime adapter. Voice model selection is pinned only
// after Arabic voice availability and redistribution terms are checked.
class PiperTts {
public:
    virtual ~PiperTts() = default;
    virtual bool synthesizeArabic(const std::string &text, const std::string &wav_path,
                                  SpeechOutput *output, std::string *error) = 0;
};
} // namespace vz
