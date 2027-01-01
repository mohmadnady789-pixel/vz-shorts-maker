#pragma once

#include <string>
#include <vector>

namespace vz {

struct CaptionBoxStyle {
    bool enabled = true;
    std::string position = "bottom";
    std::string background = "#000000CC";
    std::string text_color = "#FFFFFF";
    int font_size_px = 40;
    int padding_px = 18;
};

struct TopBarStyle {
    bool enabled = false;
    std::string text;
    std::string background;
    std::string text_color;
    int height_px = 80;
};

struct StyleLayout {
    int safe_margin_px = 72;
    int title_size_px = 96;
    int body_size_px = 52;
    std::string text_align = "right";
    CaptionBoxStyle caption_box;
    TopBarStyle top_bar;
};

struct LoudnessStyle {
    double target_lufs = -14.0;
    double true_peak_db = -1.0;
};

struct StylePack {
    std::string id;
    std::string name;
    int version = 1;
    int fps = 30;
    int duration_min_sec = 12;
    int duration_max_sec = 25;
    std::string background;
    std::string background_alt;
    std::string text_color;
    std::string accent;
    std::string highlight;
    std::string danger_color;
    std::string font_family;
    StyleLayout layout;
    int hook_max_words = 7;
    int card_max_words = 12;
    int cards_min = 3;
    int cards_max = 4;
    int min_scenes = 3;
    int max_scenes = 8;
    std::string hook_type = "question_or_statement";
    std::string cta_text_default;
    std::vector<std::string> emphasis_on;
    std::string audio_mode = "voice_with_sfx";
    std::vector<std::string> sfx_allowed;
    bool sfx_tonal = false;
    int gap_between_scenes_ms = 250;
    std::string tts_engine = "silma";
    std::string tts_voice = "ar_msa_default";
    double tts_speed = 1.0;
    LoudnessStyle loudness;
    bool allow_still_images = false;
    bool allow_broll = false;
    bool allow_flat_shapes = true;
    bool allow_characters_no_features = true;
    bool allow_characters_with_features = false;
    bool allow_music = false;
    bool allow_sfx_nontonal = true;
    bool allow_sfx_tonal = false;
    bool allow_external_assets = false;
    bool allow_procedural_only = true;
    std::string renderer;
};

bool parseStylePack(const std::string &json, StylePack *style, std::string *error = nullptr);
bool loadStylePackFile(const std::string &path, StylePack *style, std::string *error = nullptr);

} // namespace vz
