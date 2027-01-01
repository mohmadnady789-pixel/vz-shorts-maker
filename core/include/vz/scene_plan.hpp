#pragma once

#include "vz/json_value.hpp"
#include <optional>
#include <string>
#include <vector>

namespace vz {

struct Scene {
    std::string type;
    std::string text;
    std::vector<std::string> emphasis;
    std::optional<std::string> icon;
    std::string anim;
    std::optional<std::string> caption;
    std::optional<std::string> illustration_id;
    std::optional<std::string> callout;
    std::optional<JsonValue> stat;
    std::optional<JsonValue> avatar;
};

struct ScenePlan {
    std::string schema_version = "3.1";
    std::string style_id;
    std::vector<Scene> scenes;
};

bool validateScenePlan(const ScenePlan &plan, std::vector<std::string> *errors = nullptr);
bool parseScenePlan(const std::string &json, ScenePlan *plan, std::string *error = nullptr);
std::string serializeScenePlan(const ScenePlan &plan, int indent = 2);

} // namespace vz
