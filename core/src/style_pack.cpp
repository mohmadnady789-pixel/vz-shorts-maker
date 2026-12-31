#include "vz/style_pack.hpp"
#include "vz/json_value.hpp"
#include <fstream>
#include <iterator>
#include <regex>
#include <cmath>
#include <limits>

namespace vz {
namespace {
const JsonValue *field(const JsonValue &v, const char *key) { return v.find(key); }
bool getString(const JsonValue &v, const char *key, std::string &out, const std::string &where, std::string *error) {
    const JsonValue *p = field(v, key);
    if (!p || !p->isString()) { if (error) *error += where + "." + key + " must be a string; "; return false; }
    out = p->asString(); return true;
}
bool getInt(const JsonValue &v, const char *key, int &out, const std::string &where, std::string *error) {
    const JsonValue *p = field(v, key);
    if (!p || !p->isNumber() || std::floor(p->asNumber()) != p->asNumber() || p->asNumber() < static_cast<double>(std::numeric_limits<int>::min()) || p->asNumber() > static_cast<double>(std::numeric_limits<int>::max())) { if (error) *error += where + "." + key + " must be an integer; "; return false; }
    out = static_cast<int>(p->asNumber()); return true;
}
bool isHexColor(const std::string &value) { static const std::regex re("^#[0-9A-Fa-f]{6}$"); return std::regex_match(value, re); }
bool isSafeId(const std::string &value) { static const std::regex re("^[a-z0-9_]+$"); return std::regex_match(value, re); }
}

bool parseStylePack(const std::string &json, StylePack *style, std::string *error) {
    if (!style) { if (error) *error = "style output pointer is null"; return false; }
    try {
        const JsonValue root = JsonValue::parse(json);
        if (!root.isObject()) { if (error) *error = "style pack root must be an object"; return false; }
        StylePack parsed; std::string errors;
        getString(root,"id",parsed.id,"root",&errors);
        getString(root,"name",parsed.name,"root",&errors);
        getInt(root,"version",parsed.version,"root",&errors);
        const JsonValue *ratio = root.find("ratio");
        if (!ratio || !ratio->isString() || ratio->asString() != "9:16") errors += "ratio must be '9:16'; ";
        getInt(root,"fps",parsed.fps,"root",&errors);
        const JsonValue *duration = root.find("duration_target_sec");
        if (!duration || !duration->isArray() || duration->asArray().size() != 2U || !duration->asArray()[0].isNumber() || !duration->asArray()[1].isNumber()) errors += "duration_target_sec must be a two-number array; ";
        else {
            const double minValue=duration->asArray()[0].asNumber(), maxValue=duration->asArray()[1].asNumber();
            if(std::floor(minValue)!=minValue || std::floor(maxValue)!=maxValue || minValue<1.0 || maxValue>3600.0) errors += "duration_target_sec values must be positive integers <= 3600; ";
            else { parsed.duration_min_sec=static_cast<int>(minValue); parsed.duration_max_sec=static_cast<int>(maxValue); }
        }
        const JsonValue *theme=root.find("theme"), *rules=root.find("rules"), *audio=root.find("audio");
        if (!theme || !theme->isObject()) errors += "theme must be an object; ";
        else {
            getString(*theme,"bg",parsed.background,"theme",&errors); getString(*theme,"text",parsed.text_color,"theme",&errors);
            getString(*theme,"accent",parsed.accent,"theme",&errors); getString(*theme,"highlight",parsed.highlight,"theme",&errors);
            getString(*theme,"font_family",parsed.font_family,"theme",&errors);
        }
        if (!rules || !rules->isObject()) errors += "rules must be an object; ";
        else {
            getInt(*rules,"hook_max_words",parsed.hook_max_words,"rules",&errors); getInt(*rules,"card_max_words",parsed.card_max_words,"rules",&errors);
            getString(*rules,"cta_text_default",parsed.cta_text_default,"rules",&errors);
            const JsonValue *cards=rules->find("cards_count");
            if (!cards || !cards->isArray() || cards->asArray().size()!=2U || !cards->asArray()[0].isNumber() || !cards->asArray()[1].isNumber()) errors += "rules.cards_count must be a two-integer array; ";
            else {
                const double minCards=cards->asArray()[0].asNumber(), maxCards=cards->asArray()[1].asNumber();
                if(std::floor(minCards)!=minCards || std::floor(maxCards)!=maxCards) errors += "rules.cards_count values must be integers; ";
                else { parsed.cards_min=static_cast<int>(minCards); parsed.cards_max=static_cast<int>(maxCards); }
            }
            const JsonValue *emphasis=rules->find("emphasis_on");
            if (!emphasis || !emphasis->isArray()) errors += "rules.emphasis_on must be an array; ";
            else for (const auto &v : emphasis->asArray()) { if (!v.isString()) errors += "rules.emphasis_on entries must be strings; "; else parsed.emphasis_on.push_back(v.asString()); }
        }
        if (!audio || !audio->isObject()) errors += "audio must be an object; ";
        else {
            const auto &audioFields = audio->asObject();
            for (const auto &entry : audioFields) {
                if (entry.first != "mode" && entry.first != "sfx_pack" && entry.first != "gap_between_scenes_ms")
                    errors += "unsupported audio property '" + entry.first + "'; ";
            }
            getString(*audio,"mode",parsed.audio_mode,"audio",&errors);
            getString(*audio,"sfx_pack",parsed.sfx_pack,"audio",&errors);
            getInt(*audio,"gap_between_scenes_ms",parsed.gap_between_scenes_ms,"audio",&errors);
            if (parsed.audio_mode != "voice_only" && parsed.audio_mode != "voice_with_sfx")
                errors += "audio.mode must be voice_only or voice_with_sfx; ";
            if (parsed.sfx_pack != "minimal" && parsed.sfx_pack != "subtle")
                errors += "audio.sfx_pack must be minimal or subtle; ";
            if (parsed.gap_between_scenes_ms < 0 || parsed.gap_between_scenes_ms > 2000)
                errors += "audio.gap_between_scenes_ms must be between 0 and 2000; ";
        }
        getString(root,"renderer",parsed.renderer,"root",&errors);
        if (!isSafeId(parsed.id) || parsed.name.empty()) errors += "style id must use lowercase letters, digits or underscore, and name must not be empty; ";
        if (parsed.version < 1 || parsed.fps != 30 || parsed.duration_min_sec < 1 || parsed.duration_max_sec < parsed.duration_min_sec) errors += "invalid style version, fps, or duration range; ";
        if (parsed.hook_max_words < 1 || parsed.card_max_words < 1 || parsed.cards_min < 1 || parsed.cards_max < parsed.cards_min || parsed.cards_max > 10) errors += "invalid text/card limits; ";
        if (!isHexColor(parsed.background) || !isHexColor(parsed.text_color) || !isHexColor(parsed.accent) || !isHexColor(parsed.highlight)) errors += "theme colors must use #RRGGBB; ";
        if (errors.empty()) { *style=std::move(parsed); if (error) error->clear(); return true; }
        if (error) *error=errors;
        return false;
    } catch (const std::exception &ex) { if (error) *error=ex.what(); return false; }
}

bool loadStylePackFile(const std::string &path, StylePack *style, std::string *error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { if (error) *error="cannot open style pack: " + path; return false; }
    const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return parseStylePack(content, style, error);
}

} // namespace vz
