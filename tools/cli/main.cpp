#include "vz/renderer.hpp"
#include "vz/scene_plan.hpp"
#include "vz/style_pack.hpp"
#include "vz/fallback_planner.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
  #include <windows.h>
  #include <process.h>
#else
  #include <sys/types.h>
  #include <sys/wait.h>
  #include <unistd.h>
#endif

namespace fs = std::filesystem;
namespace {
#ifndef VZ_VERSION
#define VZ_VERSION "0.1.0"
#endif
void help() {
    std::cout
        << "VZ Shorts Maker " << VZ_VERSION << "\n"
        << "Usage:\n"
        << "  vz-shorts --cli --title TEXT --desc TEXT --style STYLE_ID --out FILE.mp4 [options]\n"
        << "  vz-shorts --dry-run --title TEXT --desc TEXT --style STYLE_ID [options]\n"
        << "  vz-shorts --plan-only --title TEXT --desc TEXT --style STYLE_ID --out PLAN.json [options]\n"
        << "  vz-shorts --verify-install [options]\n"
        << "  vz-shorts --verify-encoder [options]\n"
        << "  vz-shorts --version | --help\n\n"
        << "Options:\n"
        << "  --styles DIR       Style pack directory (default: styles)\n"
        << "  --ffmpeg PATH      FFmpeg executable (default: ffmpeg)\n"
        << "  --font PATH        Arabic-capable font file\n"
        << "  --vcodec NAME      Video encoder (default: libopenh264)\n"
        << "  --plan-only        Validate the plan and save JSON to --out\n"
        << "  --dry-run          Validate the plan and print JSON; do not render\n"
        << "  --verify-install   Check FFmpeg and the drawtext filter\n"
        << "  --verify-encoder   Encode a tiny test frame with --vcodec\n";
}
intptr_t runCommand(const std::vector<std::string>& args) {
#ifdef _WIN32
    std::vector<std::wstring> wide;
    wide.reserve(args.size());
    for (const auto& arg : args) {
        const int required = MultiByteToWideChar(CP_UTF8, 0, arg.c_str(), -1, nullptr, 0);
        if (required <= 0) return -1;
        std::wstring value(static_cast<std::size_t>(required), L'\0');
        if (MultiByteToWideChar(CP_UTF8, 0, arg.c_str(), -1, value.data(), required) <= 0) return -1;
        if (!value.empty() && value.back() == L'\0') value.pop_back();
        wide.push_back(std::move(value));
    }
    std::vector<const wchar_t*> argv;
    for (const auto& arg : wide) argv.push_back(arg.c_str());
    argv.push_back(nullptr);
    return _wspawnvp(_P_WAIT, wide.front().c_str(), argv.data());
#else
    const pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        std::vector<char*> argv;
        argv.reserve(args.size() + 1U);
        for (const auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
        argv.push_back(nullptr);
        execvp(argv.front(), argv.data());
        _exit(127);
    }
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128;
#endif
}
bool writePlan(const fs::path& path, const std::string& json, std::string* error) {
    std::error_code ec;
    const fs::path absolute = fs::absolute(path);
    if (!absolute.parent_path().empty()) fs::create_directories(absolute.parent_path(), ec);
    if (ec) {
        if (error) *error = "cannot create plan directory: " + ec.message();
        return false;
    }
    std::ofstream output(absolute, std::ios::binary | std::ios::trunc);
    if (!output) {
        if (error) *error = "cannot open plan output: " + absolute.string();
        return false;
    }
    output << json << '\n';
    output.flush();
    if (!output) {
        if (error) *error = "failed while writing plan output: " + absolute.string();
        return false;
    }
    return true;
}
bool verifyInstall(const std::string& ffmpeg, std::string* error) {
    if (runCommand({ffmpeg, "-hide_banner", "-version"}) != 0) {
        if (error) *error = "FFmpeg is missing or could not be started: " + ffmpeg;
        return false;
    }
    if (runCommand({ffmpeg, "-hide_banner", "-h", "filter=drawtext"}) != 0) {
        if (error) *error = "FFmpeg is present but the drawtext filter is unavailable";
        return false;
    }
    return true;
}
bool verifyEncoder(const std::string& ffmpeg, const std::string& encoder, std::string* error) {
    const std::vector<std::string> args = {
        ffmpeg, "-hide_banner", "-loglevel", "error", "-f", "lavfi", "-i",
        "color=c=black:s=32x32:r=1:d=1", "-frames:v", "1", "-an", "-c:v", encoder,
        "-f", "null", "-"
    };
    if (runCommand(args) != 0) {
        if (error) *error = "FFmpeg could not encode a test frame with: " + encoder;
        return false;
    }
    return true;
}
}

int main(int argc, char** argv) {
    std::string title, description, styleId, outputPath;
    std::string stylesDir = "styles", ffmpeg = "ffmpeg", font, videoEncoder = "libopenh264";
    bool planOnly = false, dryRun = false, checkInstall = false, checkEncoder = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto next = [&]() -> std::string {
            if (i + 1 >= argc) {
                std::cerr << "Missing value after " << arg << "\n";
                std::exit(2);
            }
            return argv[++i];
        };
        if (arg == "--title") title = next();
        else if (arg == "--desc") description = next();
        else if (arg == "--style") styleId = next();
        else if (arg == "--out") outputPath = next();
        else if (arg == "--styles") stylesDir = next();
        else if (arg == "--ffmpeg") ffmpeg = next();
        else if (arg == "--font") font = next();
        else if (arg == "--vcodec") videoEncoder = next();
        else if (arg == "--cli") { }
        else if (arg == "--plan-only") planOnly = true;
        else if (arg == "--dry-run") dryRun = true;
        else if (arg == "--verify-install") checkInstall = true;
        else if (arg == "--verify-encoder") checkEncoder = true;
        else if (arg == "--version") {
            std::cout << "VZ Shorts Maker " << VZ_VERSION << "\n";
            return 0;
        }
        else if (arg == "--help" || arg == "-h") {
            help();
            return 0;
        }
        else {
            std::cerr << "Unknown option: " << arg << "\n";
            help();
            return 2;
        }
    }
    if (checkInstall) {
        std::string error;
        if (!verifyInstall(ffmpeg, &error)) {
            std::cerr << "Install verification failed: " << error << "\n";
            return 10;
        }
        std::cout << "Install verification: PASS (FFmpeg and drawtext are available).\n";
    }
    if (checkEncoder) {
        std::string error;
        if (!verifyEncoder(ffmpeg, videoEncoder, &error)) {
            std::cerr << "Encoder verification failed: " << error << "\n";
            return 11;
        }
        std::cout << "Encoder verification: PASS (" << videoEncoder << ").\n";
    }
    if (checkInstall || checkEncoder) {
        if (title.empty() && description.empty() && styleId.empty() && outputPath.empty()) return 0;
    }
    if (title.empty() || description.empty() || styleId.empty()) {
        std::cerr << "--title, --desc and --style are required for planning/rendering.\n";
        help();
        return 2;
    }
    if (!planOnly && !dryRun && outputPath.empty()) {
        std::cerr << "--out is required unless --plan-only or --dry-run is selected.\n";
        help();
        return 2;
    }
    if (planOnly && outputPath.empty()) {
        std::cerr << "--out PLAN.json is required with --plan-only.\n";
        return 2;
    }
    vz::StylePack style;
    std::string error;
    const fs::path stylePath = fs::path(stylesDir) / (styleId + ".json");
    if (!vz::loadStylePackFile(stylePath.string(), &style, &error)) {
        std::cerr << "Style error: " << error << "\n";
        return 3;
    }
    vz::ScenePlan plan;
    bool usedFallback = false;
    // M0 uses the schema-validated deterministic fallback until the local model
    // runner is integrated and pinned to a reviewed GGUF artifact in M1.
    if (!vz::createValidatedPlan(title, description, style, {}, &plan, &usedFallback, &error)) {
        std::cerr << "Plan error: " << error << "\n";
        return 4;
    }
    const std::string planJson = vz::serializeScenePlan(plan, 2);
    if (dryRun) {
        std::cout << planJson << "\n";
        std::cerr << "Dry run: plan validated; no MP4 was rendered.\n";
        return 0;
    }
    if (planOnly) {
        if (!writePlan(outputPath, planJson, &error)) {
            std::cerr << "Plan output error: " << error << "\n";
            return 6;
        }
        std::cout << "Validated plan saved: " << fs::absolute(outputPath).string() << "\n";
        return 0;
    }
    vz::RenderOptions options;
    options.output_path = outputPath;
    options.ffmpeg_path = ffmpeg;
    options.font_path = font;
    options.video_encoder = videoEncoder;
    if (!vz::renderShortMp4(plan, style, options, &error)) {
        std::cerr << "Render error: " << error << "\n";
        return 5;
    }
    std::cout << "Created: " << fs::absolute(outputPath).string() << "\n"
              << "Size: " << fs::file_size(outputPath) << " bytes\n"
              << "Resolution: 1080x1920 (9:16), FPS: 30\n"
              << "Planner: Rule-Based fallback (local model integration is pending)\n"
              << "Audio: procedural SFX only (Arabic TTS is pending)\n";
    return 0;
}