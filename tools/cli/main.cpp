#include "vz/renderer.hpp"
#include "vz/scene_plan.hpp"
#include "vz/style_pack.hpp"
#include "vz/fallback_planner.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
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
        << "  vz-shorts --cli --style STYLE_ID --plan-json PLAN.json --out FILE.mp4 [options]\n"
        << "  vz-shorts --verify-install [options]\n"
        << "  vz-shorts --verify-encoder [options]\n"
        << "  vz-shorts --version | --help\n\n"
        << "Options:\n"
        << "  --styles DIR       Style pack directory (default: styles)\n"
        << "  --plan-json FILE   Render a validated ScenePlan v3.1 JSON file\n"
        << "  --ffmpeg PATH      FFmpeg executable (default: ffmpeg)\n"
        << "  --font PATH        Arabic-capable font file\n"
        << "  --voice-wav FILE   Mix a locally synthesized Arabic TTS WAV; no music\n"
        << "  --voice-reference FILE --voice-reference-text TEXT  Synthesize with local SILMA\n"
        << "  --sfx-preview       Explicit test-only SFX preview without speech\n"
        << "  --tts-python PATH  Python interpreter (default: python3)\n"
        << "  --tts-script PATH  Local SILMA adapter (default: tools/tts/silma_local.py)\n"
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
    std::string title, description, styleId, outputPath, planJsonPath, voiceWav, voiceReference, voiceReferenceText;
    std::string stylesDir = "styles", ffmpeg = "ffmpeg", font, videoEncoder = "libopenh264";
    std::string ttsPython = "python", ttsScript = "tools/tts/silma_local.py";
    bool planOnly = false, dryRun = false, checkInstall = false, checkEncoder = false, sfxPreview = false;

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
        else if (arg == "--plan-json") planJsonPath = next();
        else if (arg == "--voice-wav") voiceWav = next();
        else if (arg == "--voice-reference") voiceReference = next();
        else if (arg == "--voice-reference-text") voiceReferenceText = next();
        else if (arg == "--sfx-preview") sfxPreview = true;
        else if (arg == "--tts-python") ttsPython = next();
        else if (arg == "--tts-script") ttsScript = next();
        else if (arg == "--styles") stylesDir = next();
        else if (arg == "--ffmpeg") ffmpeg = next();
        else if (arg == "--font") font = next();
        else if (arg == "--vcodec") videoEncoder = next();
        else if (arg == "--cli") { /* Explicit CLI mode; this executable is already the CLI. */ }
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

    if (styleId.empty() || (planJsonPath.empty() && (title.empty() || description.empty()))) {
        std::cerr << "--style is required; --title and --desc are required unless --plan-json is supplied.\n";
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
    if (!planJsonPath.empty()) {
        std::ifstream planInput(planJsonPath, std::ios::binary);
        if (!planInput) {
            std::cerr << "Cannot open ScenePlan JSON: " << planJsonPath << "\n";
            return 4;
        }
        const std::string source((std::istreambuf_iterator<char>(planInput)), std::istreambuf_iterator<char>());
        if (!vz::parseScenePlan(source, &plan, &error) || plan.style_id != style.id) {
            std::cerr << "ScenePlan error: " << (error.empty() ? "plan style_id does not match selected style" : error) << "\n";
            return 4;
        }
    } else {
        // The deterministic, schema-validated fallback remains available while
        // a locally provisioned planner model is absent.
        if (!vz::createValidatedPlan(title, description, style, {}, &plan, &usedFallback, &error)) {
            std::cerr << "Plan error: " << error << "\n";
            return 4;
        }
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

    if (voiceWav.empty() && voiceReference.empty() && !sfxPreview) {
        std::cerr << "Arabic TTS is required for a production render. Supply --voice-reference with a licensed local speaker sample or --voice-wav. Use --sfx-preview only for test renders.\n";
        return 2;
    }
    if (!voiceWav.empty() && !voiceReference.empty()) {
        std::cerr << "Choose either --voice-wav or --voice-reference, not both.\n";
        return 2;
    }
    if (!voiceReference.empty() && voiceReferenceText.empty()) {
        std::cerr << "--voice-reference-text is required with --voice-reference.\n";
        return 2;
    }
    fs::path generatedVoice;
    fs::path generatedPlan;
    if (!voiceReference.empty()) {
        if (!fs::exists(ttsScript)) {
            std::cerr << "SILMA adapter script not found: " << ttsScript << "\n";
            return 12;
        }
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        generatedVoice = fs::temp_directory_path() / ("vz-silma-" + std::to_string(nonce) + ".wav");
        std::string planPath = planJsonPath;
        if (planPath.empty()) {
            generatedPlan = fs::temp_directory_path() / ("vz-plan-" + std::to_string(nonce) + ".json");
            if (!writePlan(generatedPlan, vz::serializeScenePlan(plan, 2), &error)) {
                std::cerr << "Cannot prepare TTS ScenePlan: " << error << "\n";
                return 12;
            }
            planPath = generatedPlan.string();
        }
        const std::vector<std::string> ttsArgs = {ttsPython, ttsScript, "--scene-plan", planPath,
            "--reference-audio", voiceReference, "--reference-text", voiceReferenceText,
            "--output", generatedVoice.string(), "--speed", std::to_string(style.tts_speed),
            "--gap-ms", std::to_string(style.gap_between_scenes_ms),
            "--duration-seconds", std::to_string(std::clamp(20, style.duration_min_sec, style.duration_max_sec))};
        const intptr_t ttsExit = runCommand(ttsArgs);
        if (ttsExit != 0 || !fs::exists(generatedVoice)) {
            std::cerr << "Local SILMA TTS failed (exit " << ttsExit << "). Confirm silma-tts and its model weights are installed locally, and use a licensed reference voice.\n";
            std::error_code cleanup; if (!generatedPlan.empty()) fs::remove(generatedPlan,cleanup);
            return 12;
        }
        voiceWav = generatedVoice.string();
    }

    vz::RenderOptions options;
    options.output_path = outputPath;
    options.ffmpeg_path = ffmpeg;
    options.font_path = font;
    options.voice_wav_path = voiceWav;
    options.video_encoder = videoEncoder;
    const bool rendered = vz::renderShortMp4(plan, style, options, &error);
    std::error_code cleanup;
    if (!generatedVoice.empty()) fs::remove(generatedVoice,cleanup);
    if (!generatedPlan.empty()) fs::remove(generatedPlan,cleanup);
    if (!rendered) {
        std::cerr << "Render error: " << error << "\n";
        return 5;
    }
    std::cout << "Created: " << fs::absolute(outputPath).string() << "\n"
              << "Size: " << fs::file_size(outputPath) << " bytes\n"
              << "Resolution: 1080x1920 (9:16), FPS: 30\n"
              << "Planner: " << (planJsonPath.empty() ? "Rule-Based fallback" : "Supplied ScenePlan v3.1") << "\n"
              << "Audio: " << (voiceWav.empty() ? "procedural non-tonal whoosh/click SFX preview (no TTS voice was supplied)" : "local SILMA speech + procedural non-tonal whoosh/click SFX") << ".\n";
    return 0;
}
