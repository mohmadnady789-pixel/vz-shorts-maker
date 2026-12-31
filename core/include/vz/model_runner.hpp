#pragma once
#include "vz/scene_plan.hpp"
#include "vz/style_pack.hpp"
#include <optional>
#include <string>

namespace vz {

// M1 implementation will embed/link llama.cpp and load a local Qwen2.5 GGUF.
// This interface deliberately exposes no network client or external AI API.
class ModelRunner {
public:
    virtual ~ModelRunner() = default;
    virtual std::optional<std::string> generatePlanJson(const std::string &title,
        const std::string &description, const StylePack &style,
        const std::string &fewShotJsonl) = 0;
};

} // namespace vz
