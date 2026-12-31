#include "vz/scene_plan.hpp"

#include <algorithm>
#include <set>

namespace vz {
namespace {
void addError(std::vector<std::string> *errors, const std::string &message) { if (errors) errors->push_back(message); }
bool hasOnlyKeys(const JsonValue &value, const std::set<std::string> &allowed, const std::string &where, std::vector<std::string> *errors) {
    if (!value.isObject()) { addError(errors, where + " must be an object"); return false; }
    bool valid = true;
    for (const auto &entry : value.asObject()) if (allowed.count(entry.first) == 0U) { addError(errors, where + " contains unknown property '" + entry.first + "'"); valid = false; }
    return valid;
}
const JsonValue *required(const JsonValue &value, const std::string &key, std::vector<std::string> *errors, const std::string &where) {
    const JsonValue *field = value.find(key);
    if (!field) addError(errors, where + " is missing required property '" + key + "'");
    return field;
}
}

bool validateScenePlan(const ScenePlan &plan, std::vector<std::string> *errors) {
    if (errors) errors->clear();
    bool valid = true;
    if (plan.style_id.empty()) { addError(errors, "style_id must not be empty"); valid = false; }
    if (plan.scenes.size() < 2U || plan.scenes.size() > 12U) { addError(errors, "scenes must contain between 2 and 12 items"); valid = false; }
    const std::set<std::string> types{"hook", "card", "highlight", "cta"};
    const std::set<std::string> animations{"pop", "slideUp", "scalePulse", "pulse"};
    for (std::size_t i = 0; i < plan.scenes.size(); ++i) {
        const Scene &scene = plan.scenes[i];
        const std::string prefix = "scenes[" + std::to_string(i) + "]";
        if (types.count(scene.type) == 0U) { addError(errors, prefix + ".type is invalid"); valid = false; }
        if (utf8CodepointCount(scene.text) > 80U) { addError(errors, prefix + ".text exceeds 80 characters"); valid = false; }
        if (scene.text.empty()) { addError(errors, prefix + ".text must not be empty"); valid = false; }
        if (animations.count(scene.anim) == 0U) { addError(errors, prefix + ".anim is invalid"); valid = false; }
        if (scene.icon && scene.icon->empty()) { addError(errors, prefix + ".icon must be a non-empty string when present"); valid = false; }
        for (const auto &word : scene.emphasis) if (word.empty()) { addError(errors, prefix + ".emphasis entries must not be empty"); valid = false; }
    }
    return valid;
}

bool parseScenePlan(const std::string &json, ScenePlan *plan, std::string *error) {
    if (!plan) { if (error) *error = "plan output pointer is null"; return false; }
    if (error) error->clear();
    std::vector<std::string> errors;
    try {
        const JsonValue root = JsonValue::parse(json);
        if (!hasOnlyKeys(root, {"style_id", "scenes"}, "root", &errors)) { if (error) { for (const auto &e : errors) *error += e + "; "; } return false; }
        const JsonValue *style = required(root, "style_id", &errors, "root");
        const JsonValue *scenes = required(root, "scenes", &errors, "root");
        if (!style || !style->isString()) addError(&errors, "style_id must be a string");
        if (!scenes || !scenes->isArray()) addError(&errors, "scenes must be an array");
        if (!errors.empty()) { if (error) { for (const auto &e : errors) *error += e + "; "; } return false; }

        ScenePlan parsed;
        parsed.style_id = style->asString();
        const auto &items = scenes->asArray();
        for (std::size_t i = 0; i < items.size(); ++i) {
            const JsonValue &item = items[i];
            const std::string where = "scenes[" + std::to_string(i) + "]";
            hasOnlyKeys(item, {"type", "text", "emphasis", "icon", "anim"}, where, &errors);
            const JsonValue *type = required(item, "type", &errors, where);
            const JsonValue *text = required(item, "text", &errors, where);
            const JsonValue *emphasis = required(item, "emphasis", &errors, where);
            const JsonValue *anim = required(item, "anim", &errors, where);
            const JsonValue *icon = item.find("icon");
            Scene scene;
            if (type && type->isString()) scene.type = type->asString(); else addError(&errors, where + ".type must be a string");
            if (text && text->isString()) scene.text = text->asString(); else addError(&errors, where + ".text must be a string");
            if (anim && anim->isString()) scene.anim = anim->asString(); else addError(&errors, where + ".anim must be a string");
            if (emphasis && emphasis->isArray()) {
                for (const JsonValue &entry : emphasis->asArray()) {
                    if (!entry.isString()) addError(&errors, where + ".emphasis entries must be strings");
                    else scene.emphasis.push_back(entry.asString());
                }
            } else addError(&errors, where + ".emphasis must be an array of strings");
            if (icon) {
                if (icon->isString()) scene.icon = icon->asString();
                else addError(&errors, where + ".icon must be a string when present");
            }
            parsed.scenes.push_back(std::move(scene));
        }
        if (!errors.empty()) { if (error) { for (const auto &e : errors) *error += e + "; "; } return false; }
        std::vector<std::string> validationErrors;
        if (!validateScenePlan(parsed, &validationErrors)) {
            if (error) { for (const auto &e : validationErrors) *error += e + "; "; }
            return false;
        }
        *plan = std::move(parsed);
        if (error) error->clear();
        return true;
    } catch (const std::exception &ex) {
        if (error) *error = ex.what();
        return false;
    }
}

std::string serializeScenePlan(const ScenePlan &plan, int indent) {
    JsonValue::Object root;
    root.emplace("style_id", JsonValue(plan.style_id));
    JsonValue::Array scenes;
    for (const Scene &scene : plan.scenes) {
        JsonValue::Object item;
        item.emplace("type", JsonValue(scene.type));
        item.emplace("text", JsonValue(scene.text));
        JsonValue::Array emphasis;
        for (const std::string &word : scene.emphasis) emphasis.emplace_back(JsonValue(word));
        item.emplace("emphasis", JsonValue(std::move(emphasis)));
        if (scene.icon) item.emplace("icon", JsonValue(*scene.icon));
        item.emplace("anim", JsonValue(scene.anim));
        scenes.emplace_back(JsonValue(std::move(item)));
    }
    root.emplace("scenes", JsonValue(std::move(scenes)));
    return JsonValue(std::move(root)).dump(indent);
}

} // namespace vz
