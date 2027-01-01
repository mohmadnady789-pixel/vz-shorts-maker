#pragma once
#include "vz/scene_plan.hpp"
#include "vz/style_pack.hpp"
#include <atomic>
#include <string>

namespace vz {
struct RenderOptions {
    std::string output_path;
    std::string ffmpeg_path = "ffmpeg";
    std::string font_path;
    std::string voice_wav_path; // Optional locally synthesized SILMA speech WAV; never downloaded by the renderer.
    std::string video_encoder = "libopenh264";
    int width = 1080;
    int height = 1920;
    const std::atomic_bool *cancel_requested = nullptr;
};

// M0 procedural renderer: vertical MP4 cards with procedural SFX only (no music).
// M2 replaces the desktop backend with QPainter; Android uses Skia/Canvas while
// keeping the same ScenePlan and StylePack contracts.
bool renderShortMp4(const ScenePlan &plan, const StylePack &style,
                    const RenderOptions &options, std::string *error = nullptr);

} // namespace vz
