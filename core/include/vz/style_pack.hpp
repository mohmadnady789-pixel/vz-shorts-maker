#pragma once
#include <string>
#include <vector>

namespace vz {

struct StylePack {
    std::string id;
    std::string name;
    int version = 1;
    int fps = 30;
    int duration_min_sec = 12;
    int duration_max_sec = 25;
    std::string background;
    std::string text_color;
    std::string accent;
    std::string highlight;
    std::string font_family;
    int hook_max_words = 7;
    int card_max_words = 12;
    int cards_min = 3;
    int cards_max = 4;
    std::string cta_text_default;
    std::vector<std::string> emphasis_on;
    std::string audio_mode = "voice_with_sfx";
    std::string sfx_pack = "subtle";
    int gap_between_scenes_ms = 250;
    std::string renderer;
};

bool parseStylePack(const std::string &json, StylePack *style, std::string *error = nullptr);
bool loadStylePackFile(const std::string &path, StylePack *style, std::string *error = nullptr);

} // namespace vz
