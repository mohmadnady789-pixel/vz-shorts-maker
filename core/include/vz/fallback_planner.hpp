#pragma once
#include "vz/model_runner.hpp"
#include <functional>
#include <string>
namespace vz {
ScenePlan makeRuleBasedFallbackPlan(const std::string &title, const std::string &description, const StylePack &style);
// The callback is tried at most twice. Invalid/missing model output falls back
// deterministically; the resulting plan is always validated before returning.
using PlanGenerator = std::function<std::optional<std::string>(int attempt)>;
bool createValidatedPlan(const std::string &title, const std::string &description,
                         const StylePack &style, const PlanGenerator &generator,
                         ScenePlan *plan, bool *used_fallback, std::string *error = nullptr);
} // namespace vz
