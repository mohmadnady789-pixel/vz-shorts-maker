#include "vz/style_pack.hpp"
#include "vz/json_value.hpp"

#include <cmath>
#include <fstream>
#include <iterator>
#include <limits>
#include <regex>
#include <set>

namespace vz {
namespace {
const JsonValue *field(const JsonValue &value, const char *key) { return value.find(key); }
void add(std::string *error, const std::string &message) { if (error) *error += message + "; "; }
bool onlyKeys(const JsonValue &value, const std::set<std::string> &allowed, const std::string &where, std::string *error) {
    if (!value.isObject()) { add(error, where + " must be an object"); return false; }
    bool valid = true;
    for (const auto &entry : value.asObject()) {
        if (allowed.count(entry.first) == 0U) { add(error, where + " contains unsupported property '" + entry.first + "'"); valid = false; }
    }
    return valid;
}
bool getString(const JsonValue &value, const char *key, std::string &out, const std::string &where, std::string *error, bool required = true) {
    const JsonValue *item = field(value, key);
    if (!item) { if (required) add(error, where + "." + key + " is required"); return !required; }
    if (!item->isString()) { add(error, where + "." + key + " must be a string"); return false; }
    out = item->asString(); return true;
}
bool getInt(const JsonValue &value, const char *key, int &out, const std::string &where, std::string *error, bool required = true) {
    const JsonValue *item = field(value, key);
    if (!item) { if (required) add(error, where + "." + key + " is required"); return !required; }
    if (!item->isNumber() || std::floor(item->asNumber()) != item->asNumber() ||
        item->asNumber() < static_cast<double>(std::numeric_limits<int>::min()) ||
        item->asNumber() > static_cast<double>(std::numeric_limits<int>::max())) {
        add(error, where + "." + key + " must be an integer"); return false;
    }
    out = static_cast<int>(item->asNumber()); return true;
}
bool getDouble(const JsonValue &value, const char *key, double &out, const std::string &where, std::string *error, bool required = true) {
    const JsonValue *item = field(value, key);
    if (!item) { if (required) add(error, where + "." + key + " is required"); return !required; }
    if (!item->isNumber() || !std::isfinite(item->asNumber())) { add(error, where + "." + key + " must be a finite number"); return false; }
    out = item->asNumber(); return true;
}
bool getBool(const JsonValue &value, const char *key, bool &out, const std::string &where, std::string *error) {
    const JsonValue *item = field(value, key);
    if (!item || !item->isBool()) { add(error, where + "." + key + " must be a boolean"); return false; }
    out = item->asBool(); return true;
}
bool hexColor(const std::string &value, bool alpha = false) {
    static const std::regex rgb("^#[0-9A-Fa-f]{6}$");
    static const std::regex rgba("^#[0-9A-Fa-f]{8}$");
    return std::regex_match(value, rgb) || (alpha && std::regex_match(value, rgba));
}
bool safeId(const std::string &value) { static const std::regex re("^[a-z0-9_]+$"); return std::regex_match(value, re); }
bool parsePair(const JsonValue &value, int &minimum, int &maximum, const std::string &where, std::string *error) {
    if (!value.isArray() || value.asArray().size() != 2U || !value.asArray()[0].isNumber() || !value.asArray()[1].isNumber()) {
        add(error, where + " must be a two-number array"); return false;
    }
    const double a = value.asArray()[0].asNumber(), b = value.asArray()[1].asNumber();
    if (std::floor(a) != a || std::floor(b) != b || a < 1 || b < a || b > 3600) {
        add(error, where + " must contain an ascending positive integer range"); return false;
    }
    minimum = static_cast<int>(a); maximum = static_cast<int>(b); return true;
}
}

bool parseStylePack(const std::string &json, StylePack *style, std::string *error) {
    if (!style) { if (error) *error = "style output pointer is null"; return false; }
    if (error) error->clear();
    try {
        const JsonValue root = JsonValue::parse(json);
        std::string errors;
        if (!onlyKeys(root, {"id","name","version","ratio","fps","duration_target_sec","theme","layout","rules","audio","assets_policy","scene_types","renderer"}, "root", &errors)) {
            if (error) *error = errors;
            return false;
        }
        StylePack parsed;
        getString(root,"id",parsed.id,"root",&errors);
        getString(root,"name",parsed.name,"root",&errors);
        getInt(root,"version",parsed.version,"root",&errors);
        getInt(root,"fps",parsed.fps,"root",&errors);
        getString(root,"renderer",parsed.renderer,"root",&errors);
        const JsonValue *ratio = root.find("ratio");
        if (!ratio || !ratio->isString() || ratio->asString() != "9:16") add(&errors,"ratio must be '9:16'");
        const JsonValue *duration = root.find("duration_target_sec");
        if (!duration) add(&errors,"duration_target_sec is required");
        else parsePair(*duration,parsed.duration_min_sec,parsed.duration_max_sec,"duration_target_sec",&errors);

        const JsonValue *theme = root.find("theme");
        if (!theme) add(&errors,"theme is required");
        else {
            onlyKeys(*theme,{"bg","bg_alt","text","accent","highlight","danger","font_family"},"theme",&errors);
            getString(*theme,"bg",parsed.background,"theme",&errors);
            getString(*theme,"bg_alt",parsed.background_alt,"theme",&errors);
            getString(*theme,"text",parsed.text_color,"theme",&errors);
            getString(*theme,"accent",parsed.accent,"theme",&errors);
            getString(*theme,"highlight",parsed.highlight,"theme",&errors);
            getString(*theme,"danger",parsed.danger_color,"theme",&errors);
            getString(*theme,"font_family",parsed.font_family,"theme",&errors);
        }

        const JsonValue *layout = root.find("layout");
        if (!layout) add(&errors,"layout is required");
        else {
            onlyKeys(*layout,{"safe_margin_px","title_size_px","body_size_px","text_align","caption_box","top_bar"},"layout",&errors);
            getInt(*layout,"safe_margin_px",parsed.layout.safe_margin_px,"layout",&errors);
            getInt(*layout,"title_size_px",parsed.layout.title_size_px,"layout",&errors);
            getInt(*layout,"body_size_px",parsed.layout.body_size_px,"layout",&errors);
            getString(*layout,"text_align",parsed.layout.text_align,"layout",&errors);
            const JsonValue *caption = layout->find("caption_box");
            if (!caption) add(&errors,"layout.caption_box is required");
            else {
                onlyKeys(*caption,{"enabled","position","bg","text","font_size_px","padding_px"},"layout.caption_box",&errors);
                getBool(*caption,"enabled",parsed.layout.caption_box.enabled,"layout.caption_box",&errors);
                getString(*caption,"position",parsed.layout.caption_box.position,"layout.caption_box",&errors);
                getString(*caption,"bg",parsed.layout.caption_box.background,"layout.caption_box",&errors);
                getString(*caption,"text",parsed.layout.caption_box.text_color,"layout.caption_box",&errors);
                getInt(*caption,"font_size_px",parsed.layout.caption_box.font_size_px,"layout.caption_box",&errors);
                getInt(*caption,"padding_px",parsed.layout.caption_box.padding_px,"layout.caption_box",&errors);
            }
            const JsonValue *top = layout->find("top_bar");
            if (top) {
                parsed.layout.top_bar.enabled = true;
                onlyKeys(*top,{"enabled","text","bg","text_color","height_px"},"layout.top_bar",&errors);
                getBool(*top,"enabled",parsed.layout.top_bar.enabled,"layout.top_bar",&errors);
                getString(*top,"text",parsed.layout.top_bar.text,"layout.top_bar",&errors);
                getString(*top,"bg",parsed.layout.top_bar.background,"layout.top_bar",&errors);
                getString(*top,"text_color",parsed.layout.top_bar.text_color,"layout.top_bar",&errors);
                getInt(*top,"height_px",parsed.layout.top_bar.height_px,"layout.top_bar",&errors);
            }
        }

        const JsonValue *rules = root.find("rules");
        if (!rules) add(&errors,"rules is required");
        else {
            onlyKeys(*rules,{"hook_type","hook_max_words","card_max_words","cards_count","min_scenes","max_scenes","cta_text_default","emphasis_on"},"rules",&errors);
            getString(*rules,"hook_type",parsed.hook_type,"rules",&errors);
            getInt(*rules,"hook_max_words",parsed.hook_max_words,"rules",&errors);
            getInt(*rules,"card_max_words",parsed.card_max_words,"rules",&errors);
            getInt(*rules,"min_scenes",parsed.min_scenes,"rules",&errors);
            getInt(*rules,"max_scenes",parsed.max_scenes,"rules",&errors);
            getString(*rules,"cta_text_default",parsed.cta_text_default,"rules",&errors);
            const JsonValue *cards = rules->find("cards_count");
            if (!cards) add(&errors,"rules.cards_count is required");
            else parsePair(*cards,parsed.cards_min,parsed.cards_max,"rules.cards_count",&errors);
            const JsonValue *emphasis = rules->find("emphasis_on");
            if (!emphasis || !emphasis->isArray()) add(&errors,"rules.emphasis_on must be an array");
            else for (const auto &item : emphasis->asArray()) {
                if (!item.isString() || item.asString().empty()) add(&errors,"rules.emphasis_on entries must be non-empty strings");
                else parsed.emphasis_on.push_back(item.asString());
            }
        }

        const JsonValue *audio = root.find("audio");
        if (!audio) add(&errors,"audio is required");
        else {
            onlyKeys(*audio,{"mode","sfx_allowed","sfx_tonal","gap_between_scenes_ms","tts_engine","tts_voice","tts_speed","loudness"},"audio",&errors);
            getString(*audio,"mode",parsed.audio_mode,"audio",&errors);
            getBool(*audio,"sfx_tonal",parsed.sfx_tonal,"audio",&errors);
            getInt(*audio,"gap_between_scenes_ms",parsed.gap_between_scenes_ms,"audio",&errors);
            getString(*audio,"tts_engine",parsed.tts_engine,"audio",&errors);
            getString(*audio,"tts_voice",parsed.tts_voice,"audio",&errors);
            getDouble(*audio,"tts_speed",parsed.tts_speed,"audio",&errors);
            const JsonValue *allowed = audio->find("sfx_allowed");
            if (!allowed || !allowed->isArray()) add(&errors,"audio.sfx_allowed must be an array");
            else for (const auto &item : allowed->asArray()) {
                if (!item.isString()) add(&errors,"audio.sfx_allowed entries must be strings");
                else parsed.sfx_allowed.push_back(item.asString());
            }
            const JsonValue *loudness = audio->find("loudness");
            if (!loudness) add(&errors,"audio.loudness is required");
            else {
                onlyKeys(*loudness,{"target_lufs","true_peak_db"},"audio.loudness",&errors);
                getDouble(*loudness,"target_lufs",parsed.loudness.target_lufs,"audio.loudness",&errors);
                getDouble(*loudness,"true_peak_db",parsed.loudness.true_peak_db,"audio.loudness",&errors);
            }
        }

        const JsonValue *policy = root.find("assets_policy");
        if (!policy) add(&errors,"assets_policy is required");
        else {
            onlyKeys(*policy,{"allow_still_images","allow_broll","allow_flat_shapes","allow_characters_no_features","allow_characters_with_features","allow_music","allow_sfx_nontonal","allow_sfx_tonal","allow_external_assets","allow_procedural_only"},"assets_policy",&errors);
            getBool(*policy,"allow_still_images",parsed.allow_still_images,"assets_policy",&errors);
            getBool(*policy,"allow_broll",parsed.allow_broll,"assets_policy",&errors);
            getBool(*policy,"allow_flat_shapes",parsed.allow_flat_shapes,"assets_policy",&errors);
            getBool(*policy,"allow_characters_no_features",parsed.allow_characters_no_features,"assets_policy",&errors);
            getBool(*policy,"allow_characters_with_features",parsed.allow_characters_with_features,"assets_policy",&errors);
            getBool(*policy,"allow_music",parsed.allow_music,"assets_policy",&errors);
            getBool(*policy,"allow_sfx_nontonal",parsed.allow_sfx_nontonal,"assets_policy",&errors);
            getBool(*policy,"allow_sfx_tonal",parsed.allow_sfx_tonal,"assets_policy",&errors);
            getBool(*policy,"allow_external_assets",parsed.allow_external_assets,"assets_policy",&errors);
            getBool(*policy,"allow_procedural_only",parsed.allow_procedural_only,"assets_policy",&errors);
        }
        const JsonValue *types = root.find("scene_types");
        if (!types || !types->isArray()) add(&errors,"scene_types must be an array");
        else {
            const std::set<std::string> requiredTypes{"hook","card","highlight","cta"};
            std::set<std::string> supplied;
            for (const auto &item : types->asArray()) {
                if (!item.isString()) add(&errors,"scene_types entries must be strings");
                else supplied.insert(item.asString());
            }
            if (supplied != requiredTypes) add(&errors,"scene_types must declare hook/card/highlight/cta");
        }

        const std::set<std::string> allowedRenderers{
            "neon_bento_v1","bold_quote_v1","real_estate_fast_v1","explainer_doc_v1","dark_ui_infographic_v1",
            "islamic_reminder_v1","news_alert_v1","tech_breakdown_v1","finance_pulse_v1","learn_steps_v1"};
        if (!safeId(parsed.id) || parsed.name.empty()) add(&errors,"style id must use lowercase letters, digits or underscore and name must be non-empty");
        if (parsed.version != 1 || parsed.fps != 30 || parsed.duration_min_sec < 1 || parsed.duration_max_sec < parsed.duration_min_sec) add(&errors,"invalid style version, fps, or duration range");
        if (!hexColor(parsed.background) || !hexColor(parsed.background_alt) || !hexColor(parsed.text_color) || !hexColor(parsed.accent) || !hexColor(parsed.highlight) || !hexColor(parsed.danger_color)) add(&errors,"theme colors must use #RRGGBB");
        if (parsed.layout.safe_margin_px < 0 || parsed.layout.safe_margin_px > 240 || parsed.layout.title_size_px < 24 || parsed.layout.title_size_px > 180 || parsed.layout.body_size_px < 20 || parsed.layout.body_size_px > 120) add(&errors,"layout dimensions are outside supported bounds");
        if (parsed.layout.text_align != "right" && parsed.layout.text_align != "center" && parsed.layout.text_align != "left") add(&errors,"layout.text_align must be right, center, or left");
        if (!parsed.layout.caption_box.enabled || parsed.layout.caption_box.position != "bottom" || !hexColor(parsed.layout.caption_box.background,true) || !hexColor(parsed.layout.caption_box.text_color) || parsed.layout.caption_box.font_size_px < 20 || parsed.layout.caption_box.padding_px < 0) add(&errors,"caption_box must be enabled, bottom-aligned and use valid colors/dimensions");
        if (parsed.layout.top_bar.enabled && (parsed.layout.top_bar.text.empty() || !hexColor(parsed.layout.top_bar.background) || !hexColor(parsed.layout.top_bar.text_color) || parsed.layout.top_bar.height_px < 32 || parsed.layout.top_bar.height_px > 240)) add(&errors,"top_bar fields are invalid");
        if (parsed.id == "news_alert" && (!parsed.layout.top_bar.enabled || parsed.layout.top_bar.text != "خبر عاجل")) add(&errors,"news_alert requires an enabled top_bar with the exact text 'خبر عاجل'");
        if (parsed.hook_max_words < 1 || parsed.card_max_words < 1 || parsed.cards_min < 1 || parsed.cards_max < parsed.cards_min || parsed.cards_max > 10 || parsed.min_scenes < 2 || parsed.max_scenes < parsed.min_scenes || parsed.max_scenes > 12) add(&errors,"invalid scene/card/text limits");
        if (parsed.gap_between_scenes_ms < 0 || parsed.gap_between_scenes_ms > 2000 || parsed.audio_mode != "voice_with_sfx" || parsed.sfx_tonal || parsed.sfx_allowed != std::vector<std::string>{"whoosh","click"}) add(&errors,"audio must use only non-tonal whoosh/click SFX and no music");
        if (parsed.tts_engine != "silma" || parsed.tts_voice != "ar_msa_default" || parsed.tts_speed < 0.5 || parsed.tts_speed > 1.5) add(&errors,"TTS must select local SILMA ar_msa_default with speed 0.5–1.5");
        if (std::abs(parsed.loudness.target_lufs + 14.0) > 0.001 || std::abs(parsed.loudness.true_peak_db + 1.0) > 0.001) add(&errors,"audio loudness must be -14 LUFS and -1 dBTP");
        if (parsed.allow_still_images || parsed.allow_broll || !parsed.allow_flat_shapes || !parsed.allow_characters_no_features || parsed.allow_characters_with_features || parsed.allow_music || !parsed.allow_sfx_nontonal || parsed.allow_sfx_tonal || parsed.allow_external_assets || !parsed.allow_procedural_only) add(&errors,"assets_policy violates procedural-only/no-music/no-face rules");
        if (allowedRenderers.count(parsed.renderer) == 0U) add(&errors,"renderer is not registered");
        if (!errors.empty()) { if (error) *error = errors; return false; }
        *style = std::move(parsed);
        return true;
    } catch (const std::exception &ex) { if (error) *error = ex.what(); return false; }
}

bool loadStylePackFile(const std::string &path, StylePack *style, std::string *error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { if (error) *error = "cannot open style pack: " + path; return false; }
    const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return parseStylePack(content, style, error);
}

} // namespace vz
