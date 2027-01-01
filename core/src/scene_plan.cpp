#include "vz/scene_plan.hpp"
#include "../render/illustrations.hpp"

#include <algorithm>
#include <cmath>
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
    const JsonValue *item = value.find(key);
    if (!item) addError(errors, where + " is missing required property '" + key + "'");
    return item;
}
bool validStat(const JsonValue &stat) {
    if (!stat.isObject()) return false;
    if (!hasOnlyKeys(stat,{"value","label"},"stat",nullptr)) return false;
    const JsonValue *value = stat.find("value"), *label = stat.find("label");
    if (!value || (!value->isString() && !value->isNumber())) return false;
    if (value->isString() && (value->asString().empty() || utf8CodepointCount(value->asString()) > 32U)) return false;
    if (value->isNumber() && !std::isfinite(value->asNumber())) return false;
    return !label || (label->isString() && utf8CodepointCount(label->asString()) <= 60U);
}
bool validAvatar(const JsonValue &avatar) {
    if (avatar.isBool()) return true;
    if (!avatar.isObject() || !hasOnlyKeys(avatar,{"type"},"avatar",nullptr)) return false;
    const JsonValue *type = avatar.find("type");
    return type && type->isString() && (type->asString()=="silhouette" || type->asString()=="geometric");
}
}

bool validateScenePlan(const ScenePlan &plan, std::vector<std::string> *errors) {
    if (errors) errors->clear();
    bool valid = true;
    if (plan.schema_version != "3.1") { addError(errors,"schema_version must be '3.1'"); valid = false; }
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
        if (scene.icon && !render::isRegisteredIllustration(*scene.icon)) { addError(errors,prefix+".icon is not registered"); valid = false; }
        if (scene.illustration_id && !render::isRegisteredIllustration(*scene.illustration_id)) { addError(errors,prefix+".illustration_id is not registered"); valid = false; }
        if (scene.caption && utf8CodepointCount(*scene.caption) > 120U) { addError(errors,prefix+".caption exceeds 120 characters"); valid = false; }
        if (scene.callout && (scene.callout->empty() || utf8CodepointCount(*scene.callout) > 120U)) { addError(errors,prefix+".callout must be 1–120 characters"); valid = false; }
        if (scene.stat && !validStat(*scene.stat)) { addError(errors,prefix+".stat must contain a string-or-number value and optional short label"); valid = false; }
        if (scene.avatar && !validAvatar(*scene.avatar)) { addError(errors,prefix+".avatar may only request a featureless silhouette or geometric avatar"); valid = false; }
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
        if (!hasOnlyKeys(root, {"schema_version","style_id", "scenes"}, "root", &errors)) { if (error) { for (const auto &e : errors) *error += e + "; "; } return false; }
        const JsonValue *version = required(root,"schema_version",&errors,"root");
        const JsonValue *style = required(root, "style_id", &errors, "root");
        const JsonValue *scenes = required(root, "scenes", &errors, "root");
        if (!version || !version->isString() || version->asString() != "3.1") addError(&errors,"schema_version must be '3.1'");
        if (!style || !style->isString()) addError(&errors, "style_id must be a string");
        if (!scenes || !scenes->isArray()) addError(&errors, "scenes must be an array");
        if (!errors.empty()) { if (error) { for (const auto &e : errors) *error += e + "; "; } return false; }

        ScenePlan parsed;
        parsed.schema_version = version->asString();
        parsed.style_id = style->asString();
        const auto &items = scenes->asArray();
        for (std::size_t i = 0; i < items.size(); ++i) {
            const JsonValue &item = items[i];
            const std::string where = "scenes[" + std::to_string(i) + "]";
            hasOnlyKeys(item, {"type","text","emphasis","icon","anim","caption","illustration_id","callout","stat","avatar"}, where, &errors);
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
            if (icon) { if (icon->isString()) scene.icon = icon->asString(); else addError(&errors, where + ".icon must be a string when present"); }
            const auto takeString = [&](const char *key, std::optional<std::string> &target) {
                if (const JsonValue *value = item.find(key)) {
                    if (value->isString()) target = value->asString();
                    else addError(&errors, where + "." + key + " must be a string when present");
                }
            };
            takeString("caption",scene.caption);
            takeString("illustration_id",scene.illustration_id);
            takeString("callout",scene.callout);
            if (const JsonValue *stat=item.find("stat")) scene.stat=*stat;
            if (const JsonValue *avatar=item.find("avatar")) scene.avatar=*avatar;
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
    root.emplace("schema_version",JsonValue(plan.schema_version));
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
        if (scene.caption) item.emplace("caption",JsonValue(*scene.caption));
        if (scene.illustration_id) item.emplace("illustration_id",JsonValue(*scene.illustration_id));
        if (scene.callout) item.emplace("callout",JsonValue(*scene.callout));
        if (scene.stat) item.emplace("stat",*scene.stat);
        if (scene.avatar) item.emplace("avatar",*scene.avatar);
        scenes.emplace_back(JsonValue(std::move(item)));
    }
    root.emplace("scenes", JsonValue(std::move(scenes)));
    return JsonValue(std::move(root)).dump(indent);
}

} // namespace vz
