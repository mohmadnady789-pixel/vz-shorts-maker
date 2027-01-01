#include "vz/renderer.hpp"
#include "vz/scene_plan.hpp"
#include "../render/illustrations.hpp"

#include <algorithm>
#include <chrono>
#include <cerrno>
#include <thread>
#include <cstdint>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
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
  #include <signal.h>
  #include <unistd.h>
#endif

namespace vz {
namespace fs = std::filesystem;
namespace {
std::string escapeFilter(const std::string &input) {
    std::string out;
    for (char c : input) {
        if (c == '\\' || c == ':' || c == '\'' || c == ',' || c == '[' || c == ']') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}
std::string alphaColor(const std::string &hex, double opacity = 1.0) {
    std::string rgb = hex;
    if (!rgb.empty() && rgb[0] == '#') rgb.erase(rgb.begin());
    if (rgb.size() == 8U) {
        const auto alpha = static_cast<unsigned int>(std::stoul(rgb.substr(6,2),nullptr,16));
        opacity *= static_cast<double>(alpha) / 255.0;
        rgb.resize(6U);
    }
    std::ostringstream out;
    out << "0x" << rgb << '@' << std::clamp(opacity,0.0,1.0);
    return out.str();
}
std::string colorValue(const std::string &hex) { return alphaColor(hex,1.0).substr(0,8U); }
std::string wrapText(const std::string &input, std::size_t limit = 24U) {
    std::vector<std::string> words;
    std::string word;
    for (unsigned char c : input) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { if (!word.empty()) { words.push_back(word); word.clear(); } }
        else word.push_back(static_cast<char>(c));
    }
    if (!word.empty()) words.push_back(word);
    std::string out, line;
    for (const auto &part : words) {
        const std::size_t proposed = utf8CodepointCount(line) + (line.empty() ? 0U : 1U) + utf8CodepointCount(part);
        if (!line.empty() && proposed > limit) { if (!out.empty()) out += '\n'; out += line; line.clear(); }
        if (!line.empty()) line += ' ';
        line += part;
    }
    if (!line.empty()) { if (!out.empty()) out += '\n'; out += line; }
    return out;
}
bool writeText(const fs::path &path, const std::string &content) {
    std::ofstream out(path,std::ios::binary);
    if (!out) return false;
    out << wrapText(content);
    return static_cast<bool>(out);
}
#ifdef _WIN32
intptr_t spawn(const std::vector<std::string> &args, const std::atomic_bool *cancel_requested) {
    std::vector<std::wstring> wide; wide.reserve(args.size());
    for (const auto &arg : args) {
        const int n = MultiByteToWideChar(CP_UTF8,0,arg.c_str(),-1,nullptr,0);
        if (n <= 0) return -1;
        std::wstring value(static_cast<std::size_t>(n),L'\0');
        MultiByteToWideChar(CP_UTF8,0,arg.c_str(),-1,value.data(),n);
        if (!value.empty() && value.back() == L'\0') value.pop_back();
        wide.push_back(std::move(value));
    }
    std::vector<const wchar_t*> argv; for (const auto &arg : wide) argv.push_back(arg.c_str()); argv.push_back(nullptr);
    if (!cancel_requested) return _wspawnvp(_P_WAIT,wide[0].c_str(),argv.data());
    auto quote = [](const std::wstring &arg) {
        std::wstring out(1,L'"');
        std::size_t slashes = 0;
        for (wchar_t ch : arg) {
            if (ch == L'\\') { ++slashes; continue; }
            if (ch == L'"') out.append(slashes * 2U + 1U,L'\\');
            else out.append(slashes,L'\\');
            out.push_back(ch);
            slashes = 0;
        }
        out.append(slashes * 2U,L'\\');
        out.push_back(L'"');
        return out;
    };
    std::wstring command;
    for (const auto &arg : wide) { if (!command.empty()) command.push_back(L' '); command += quote(arg); }
    STARTUPINFOW startup{}; startup.cb = sizeof(startup);
    PROCESS_INFORMATION info{};
    if (!CreateProcessW(nullptr,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&info)) return -1;
    CloseHandle(info.hThread);
    DWORD code = 1;
    for (;;) {
        const DWORD wait = WaitForSingleObject(info.hProcess,50);
        if (wait == WAIT_OBJECT_0) { GetExitCodeProcess(info.hProcess,&code); CloseHandle(info.hProcess); return static_cast<intptr_t>(code); }
        if (wait != WAIT_TIMEOUT) { CloseHandle(info.hProcess); return -1; }
        if (cancel_requested->load()) {
            TerminateProcess(info.hProcess,130);
            WaitForSingleObject(info.hProcess,INFINITE);
            CloseHandle(info.hProcess);
            return 130;
        }
    }
}
#else
intptr_t spawn(const std::vector<std::string> &args, const std::atomic_bool *cancel_requested) {
    const pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        std::vector<char*> argv; argv.reserve(args.size()+1U);
        for (const auto &arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
        argv.push_back(nullptr); execvp(argv[0],argv.data()); _exit(127);
    }
    int status = 0;
    for (;;) {
        const pid_t waited = waitpid(pid,&status,cancel_requested ? WNOHANG : 0);
        if (waited == pid) return WIFEXITED(status) ? WEXITSTATUS(status) : 128;
        if (waited < 0) { if (errno == EINTR) continue; return -1; }
        if (cancel_requested && cancel_requested->load()) {
            kill(pid,SIGTERM);
            while (waitpid(pid,&status,0) < 0 && errno == EINTR) {}
            return 130;
        }
        if (cancel_requested) std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}
#endif
std::string defaultFont(const std::string &requested,const std::string &family) {
    if (!requested.empty()) return requested;
#ifdef _WIN32
    const std::map<std::string,std::string> familyMap{{"Amiri-Bold","C:/Windows/Fonts/arial.ttf"},{"Cairo-Black","C:/Windows/Fonts/arial.ttf"},{"Tajawal-ExtraBold","C:/Windows/Fonts/arial.ttf"}};
    const std::vector<std::string> common={"C:/Windows/Fonts/arial.ttf","C:/Windows/Fonts/tahoma.ttf"};
#else
    const std::map<std::string,std::string> familyMap{{"Amiri-Bold","/usr/share/fonts/opentype/fonts-hosny-amiri/Amiri-Bold.ttf"}};
    const std::vector<std::string> common={"/usr/share/fonts/truetype/noto/NotoSansArabic-Regular.ttf","/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"};
#endif
    const auto exact = familyMap.find(family);
    if (exact != familyMap.end() && fs::exists(exact->second)) return exact->second;
    for (const auto &candidate : common) if (fs::exists(candidate)) return candidate;
    return {};
}
void appendBox(std::ostringstream &filters,int x,int y,int w,int h,const std::string &color,double opacity=1.0,
                int thickness=-1,double start=-1.0,double end=-1.0) {
    filters << "drawbox=x=" << x << ":y=" << y << ":w=" << w << ":h=" << h
            << ":color=" << alphaColor(color,opacity) << ":t=" << (thickness < 0 ? std::string("fill") : std::to_string(thickness));
    if (start >= 0.0 && end > start) filters << ":enable='gte(t," << start << ")*lt(t," << end << ")'";
    filters << ",";
}
void appendIllustration(std::ostringstream &filters,const std::string &id,const StylePack &style,
                        int x,int y,int w,int h,double opacity=0.95,double start=-1.0,double end=-1.0) {
    const auto icon = render::makeIllustration(id,1.0);
    if (icon.primitives.empty()) return;
    const std::string color = style.accent;
    const int stroke = std::max(3,static_cast<int>(std::llround(7.0 * static_cast<double>(w) / 300.0)));
    for (const auto &primitive : icon.primitives) {
        if (primitive.points.empty()) continue;
        const auto px = [&](double v) { return x + static_cast<int>(std::llround(v * w)); };
        const auto py = [&](double v) { return y + static_cast<int>(std::llround(v * h)); };
        if (primitive.kind == render::PrimitiveKind::Rectangle || primitive.kind == render::PrimitiveKind::Ellipse) {
            const auto a=primitive.points.front(), b=primitive.points.back();
            const int left=px(a.x),top=py(a.y),width=std::max(stroke,px(b.x)-px(a.x)),height=std::max(stroke,py(b.y)-py(a.y));
            if (primitive.kind == render::PrimitiveKind::Ellipse) {
                // Deterministic ring approximation built from procedural short rectangles.
                if (primitive.filled) appendBox(filters,left,top,width,height,color,opacity,-1,start,end);
                else {
                    appendBox(filters,left+width/2-stroke/2,top,stroke,stroke,color,opacity,-1,start,end);
                    appendBox(filters,left+width-stroke,top+height/4,stroke,stroke,color,opacity,-1,start,end);
                    appendBox(filters,left+width-stroke,top+3*height/4,stroke,stroke,color,opacity,-1,start,end);
                    appendBox(filters,left+width/2-stroke/2,top+height-stroke,stroke,stroke,color,opacity,-1,start,end);
                    appendBox(filters,left,top+3*height/4,stroke,stroke,color,opacity,-1,start,end);
                    appendBox(filters,left,top+height/4,stroke,stroke,color,opacity,-1,start,end);
                }
            } else appendBox(filters,left,top,width,height,color,opacity,primitive.filled ? -1 : stroke,start,end);
        } else {
            // A bounded procedural vector stroke; Qt/Canvas consumers use the exact path geometry.
            for (std::size_t i=1;i<primitive.points.size();++i) {
                const auto a=primitive.points[i-1U],b=primitive.points[i];
                const int x1=px(a.x),y1=py(a.y),x2=px(b.x),y2=py(b.y);
                if (std::abs(x2-x1) >= std::abs(y2-y1)) appendBox(filters,std::min(x1,x2),std::min(y1,y2),std::max(stroke,std::abs(x2-x1)),stroke,color,opacity,-1,start,end);
                else appendBox(filters,std::min(x1,x2),std::min(y1,y2),stroke,std::max(stroke,std::abs(y2-y1)),color,opacity,-1,start,end);
            }
        }
    }
}
void appendText(std::ostringstream &filters,const fs::path &font,const fs::path &file,
                const std::string &color,int size,const std::string &xExpr,const std::string &yExpr,
                double start,double end,const std::string &alphaExpr="1") {
    filters << "drawtext=fontfile='" << escapeFilter(font.string()) << "':textfile='" << escapeFilter(file.string())
            << "':text_shaping=1:fontcolor=" << colorValue(color) << ":fontsize=" << size
            << ":line_spacing=10:x=" << xExpr << ":y=" << yExpr << ":alpha=" << alphaExpr
            << ":enable='gte(t," << start << ")*lt(t," << end << ")',";
}
}

bool renderShortMp4(const ScenePlan &plan,const StylePack &style,const RenderOptions &options,std::string *error) {
    std::vector<std::string> validation;
    if (!validateScenePlan(plan,&validation)) { if (error) *error="invalid scene plan: " + (validation.empty()?std::string("unknown validation error"):validation.front()); return false; }
    if (plan.style_id != style.id) { if (error) *error="scene plan does not match selected style"; return false; }
    if (options.width != 1080 || options.height != 1920) { if (error) *error="renderer requires 1080x1920 (9:16)"; return false; }
    if (!style.allow_procedural_only || style.allow_music || style.allow_still_images || style.allow_external_assets || style.allow_characters_with_features) {
        if (error) *error="style assets policy is not allowed for this renderer";
        return false;
    }
    if (!options.voice_wav_path.empty() && !fs::is_regular_file(options.voice_wav_path)) {
        if (error) *error="local SILMA voice WAV does not exist: " + options.voice_wav_path;
        return false;
    }
    const std::string font = defaultFont(options.font_path,style.font_family);
    if (font.empty() || !fs::exists(font)) { if (error) *error="Arabic-capable font not found; pass --font with a locally installed and licensed Arabic font"; return false; }
    const fs::path output = fs::absolute(options.output_path);
    std::error_code ec; fs::create_directories(output.parent_path(),ec);
    if (ec) { if (error) *error="cannot create output directory: " + ec.message(); return false; }
    const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path temp=output.parent_path()/(".vzshorts-"+std::to_string(stamp));
    fs::create_directories(temp,ec);
    if (ec) { if (error) *error="cannot create render workspace"; return false; }

    const int targetDuration = std::clamp(20,style.duration_min_sec,style.duration_max_sec);
    const double duration=static_cast<double>(targetDuration);
    const double segment=duration/static_cast<double>(plan.scenes.size());
    const int margin=style.layout.safe_margin_px;
    const int captionHeight=std::max(140,style.layout.caption_box.font_size_px*4+style.layout.caption_box.padding_px*2);
    const int captionY=options.height-captionHeight-margin/2;
    const int captionX=margin;
    const int captionW=options.width-margin*2;
    const int titleY=std::max(250,options.height/2-style.layout.body_size_px*2);
    const int titleSize=style.layout.title_size_px;
    const int bodySize=style.layout.body_size_px;
    std::ostringstream filters;
    const fs::path topBarText=temp/"top-bar.txt";
    if (style.layout.top_bar.enabled && !writeText(topBarText,style.layout.top_bar.text)) {
        fs::remove_all(temp,ec); if (error) *error="cannot write top bar text"; return false;
    }
    for (std::size_t i=0;i<plan.scenes.size();++i) {
        const Scene &scene=plan.scenes[i];
        const fs::path textFile=temp/("scene-"+std::to_string(i+1U)+".txt");
        const std::string captionText=scene.caption && !scene.caption->empty() ? *scene.caption : scene.text;
        const fs::path captionFile=temp/("caption-"+std::to_string(i+1U)+".txt");
        if (!writeText(textFile,scene.text) || !writeText(captionFile,captionText)) {
            fs::remove_all(temp,ec); if (error) *error="cannot write scene/caption text"; return false;
        }
        const double start=segment*static_cast<double>(i),end=segment*static_cast<double>(i+1U);
        // Renderer-specific procedural composition: backgrounds, bars and geometry only.
        const std::string &renderer=style.renderer;
        if (renderer=="dark_ui_infographic_v1" || renderer=="tech_breakdown_v1") {
            for (int gx=90;gx<options.width;gx+=120) appendBox(filters,gx,0,2,options.height,style.background_alt,0.24,-1);
            for (int gy=120;gy<options.height;gy+=120) appendBox(filters,0,gy,options.width,2,style.background_alt,0.24,-1);
        } else if (renderer=="explainer_doc_v1") {
            appendBox(filters,margin,180,options.width-margin*2,options.height-360,style.background_alt,0.42,4);
            appendBox(filters,margin,180,16,options.height-360,style.accent,0.9,-1);
        } else if (renderer=="islamic_reminder_v1") {
            appendBox(filters,options.width/2-300,250,600,600,style.accent,0.09,3);
            appendBox(filters,options.width/2-230,320,460,460,style.accent,0.08,3);
        } else if (renderer=="finance_pulse_v1") {
            appendBox(filters,margin,options.height-650,options.width-margin*2,3,style.highlight,0.55,-1);
            appendIllustration(filters,"chart_candlestick",style,margin+80,options.height-630,options.width-margin*2-160,310,0.75);
        } else if (renderer=="learn_steps_v1") {
            appendBox(filters,margin,220,options.width-margin*2,options.height-600,style.accent,0.24,4);
        }

        // Registered illustration IDs only; no image, SVG, remote path or audio asset is opened.
        std::string illustration;
        if (scene.illustration_id) illustration=*scene.illustration_id;
        else if (scene.icon) illustration=*scene.icon;
        else if (scene.avatar && ((scene.avatar->isBool() && scene.avatar->asBool()) || scene.avatar->isObject())) illustration="avatar_silhouette_node";
        if (!illustration.empty()) appendIllustration(filters,illustration,style,options.width/2-165,260,330,330,0.96,start,end);

        // The news top bar is data-driven and visible throughout every scene.
        if (style.layout.top_bar.enabled) {
            const int height=style.layout.top_bar.height_px;
            const double pulse=(renderer=="news_alert_v1" && scene.type=="hook") ? 0.92 : 1.0;
            appendBox(filters,0,0,options.width,height,style.layout.top_bar.background,pulse,-1);
            const double fs=std::max(24.0,static_cast<double>(height)*0.42);
            const std::string size=std::to_string(static_cast<int>(fs));
            filters << "drawtext=fontfile='"<<escapeFilter(font)<<"':textfile='"<<escapeFilter(topBarText.string())
                    <<"':text_shaping=1:fontcolor="<<colorValue(style.layout.top_bar.text_color)<<":fontsize="<<size
                    <<":x=(w-text_w)/2:y=("<<height<<"-text_h)/2:alpha=1,";
        }

        // Main headline/body layer.
        const std::string alignX = style.layout.text_align=="right" ? "w-text_w-"+std::to_string(margin) :
                                   style.layout.text_align=="left" ? std::to_string(margin) : "(w-text_w)/2";
        int sceneTitleY = titleY;
        if (scene.callout && scene.stat) sceneTitleY = 630;
        else if (scene.callout || scene.stat) sceneTitleY = 680;
        appendText(filters,font,textFile,style.text_color,scene.type=="hook"?titleSize:bodySize,alignX,std::to_string(sceneTitleY),start,end);

        // Stat and callout cards are optional schema-v3.1 properties. Keep a
        // numeric value and its Arabic label on separate lines so bidi layout
        // cannot interleave LTR digits with RTL glyphs.
        if (scene.stat) {
            const JsonValue *value=scene.stat->find("value");
            const JsonValue *label=scene.stat->find("label");
            if (!value) { fs::remove_all(temp,ec); if (error) *error="stat.value is required"; return false; }
            const std::string valueText=value->isString()?value->asString():value->dump(-1);
            const fs::path valueFile=temp/("stat-value-"+std::to_string(i+1U)+".txt");
            if (!writeText(valueFile,valueText)) { fs::remove_all(temp,ec); if (error) *error="cannot write stat value"; return false; }
            const int statY=options.height-820;
            appendBox(filters,margin+40,statY,options.width-margin*2-80,170,style.accent,0.18,3,start,end);
            appendText(filters,font,valueFile,style.highlight,60,"(w-text_w)/2",std::to_string(statY+18),start,end);
            if (label && label->isString() && !label->asString().empty()) {
                const fs::path labelFile=temp/("stat-label-"+std::to_string(i+1U)+".txt");
                if (!writeText(labelFile,label->asString())) { fs::remove_all(temp,ec); if (error) *error="cannot write stat label"; return false; }
                appendText(filters,font,labelFile,style.text_color,38,"(w-text_w)/2",std::to_string(statY+98),start,end);
            }
        }
        if (scene.callout) {
            const fs::path calloutFile=temp/("callout-"+std::to_string(i+1U)+".txt");
            if (!writeText(calloutFile,*scene.callout)) { fs::remove_all(temp,ec); if (error) *error="cannot write callout text"; return false; }
            appendBox(filters,margin+40,options.height-1080,options.width-margin*2-80,110,style.highlight,0.12,3,start,end);
            appendText(filters,font,calloutFile,style.text_color,42,"(w-text_w)/2",std::to_string(options.height-1050),start,end);
        }

        // Mandatory caption box, repeated on every scene. Missing caption uses scene.text.
        if (!style.layout.caption_box.enabled) { fs::remove_all(temp,ec); if (error) *error="caption_box must be enabled"; return false; }
        appendBox(filters,captionX,captionY,captionW,captionHeight,style.layout.caption_box.background,0.98,-1,start,end);
        appendBox(filters,captionX,captionY,captionW,5,style.highlight,0.96,-1,start,end);
        const std::string captionXExpr=style.layout.text_align=="right" ? "w-text_w-"+std::to_string(margin+style.layout.caption_box.padding_px) :
                                       style.layout.text_align=="left" ? std::to_string(margin+style.layout.caption_box.padding_px) : "(w-text_w)/2";
        appendText(filters,font,captionFile,style.layout.caption_box.text_color,style.layout.caption_box.font_size_px,
                   captionXExpr,std::to_string(captionY+style.layout.caption_box.padding_px+30),start,end);
    }

    struct SfxCue { std::string type; double start_seconds; double duration_seconds; };
    std::vector<SfxCue> sfxCues;
    for (std::size_t i=0;i<plan.scenes.size();++i) {
        const double sceneStart=segment*static_cast<double>(i);
        if (i>0U) sfxCues.push_back({"whoosh",std::max(0.0,sceneStart-0.08),0.18});
        sfxCues.push_back({"click",std::min(duration-0.01,sceneStart+0.06),0.01});
    }
    const fs::path filterFile=temp/"av-filter.txt";
    {
        std::ofstream out(filterFile);
        if (!out) { fs::remove_all(temp,ec); if (error) *error="cannot write FFmpeg filter script"; return false; }
        std::string filterChain = filters.str();
        while (!filterChain.empty() && filterChain.back() == ',') filterChain.pop_back();
        out << "[0:v]" << filterChain << "[vout];\n";
        if (!options.voice_wav_path.empty()) {
            out << "[1:a]aresample=48000,aformat=sample_fmts=fltp:sample_rates=48000:channel_layouts=stereo,"
                << "apad=pad_dur=" << duration << ",atrim=duration=" << duration << ",asetpts=PTS-STARTPTS[voice];\n";
        } else {
            out << "[1:a]anull[silence];\n";
        }
        for (std::size_t i=0;i<sfxCues.size();++i) {
            const int inputIndex=static_cast<int>(i)+2;
            const int delayMs=static_cast<int>(std::llround(sfxCues[i].start_seconds*1000.0));
            out << '['<<inputIndex<<":a]pan=stereo|c0=c0|c1=c0,";
            if (sfxCues[i].type=="whoosh") out << "highpass=f=320,lowpass=f=4200,afade=t=in:st=0:d=0.015,afade=t=out:st=0.035:d=0.145,volume=0.28,";
            else out << "highpass=f=4200,lowpass=f=11000,afade=t=out:st=0:d=0.01,volume=0.12,";
            out << "adelay=delays="<<delayMs<<'|'<<delayMs<<":all=1[sfx"<<i<<"];\n";
        }
        out << (!options.voice_wav_path.empty() ? "[voice]" : "[silence]");
        for (std::size_t i=0;i<sfxCues.size();++i) out << "[sfx"<<i<<']';
        out << "amix=inputs="<<(sfxCues.size()+1U)<<":duration=first:dropout_transition=0:normalize=0,alimiter=limit=0.891,loudnorm=I=-13:TP=-1.0:LRA=11,alimiter=limit=0.75:level=0[aout];\n";
    }

    std::vector<std::string> args={options.ffmpeg_path,"-hide_banner","-y","-f","lavfi","-i",
        "color=c="+colorValue(style.background)+":s="+std::to_string(options.width)+"x"+std::to_string(options.height)+":r=30:d="+std::to_string(duration)};
    if (!options.voice_wav_path.empty()) args.insert(args.end(),{"-i",options.voice_wav_path});
    else args.insert(args.end(),{"-f","lavfi","-i","anullsrc=channel_layout=stereo:sample_rate=48000:duration="+std::to_string(duration)});
    for (std::size_t cueIndex=0; cueIndex<sfxCues.size(); ++cueIndex) {
        const auto &cue=sfxCues[cueIndex];
        const std::uint64_t seed=0x565A0000ULL+static_cast<std::uint64_t>(cueIndex)*131ULL+(cue.type=="whoosh"?1ULL:2ULL);
        args.insert(args.end(),{"-f","lavfi","-i","anoisesrc=color=white:sample_rate=48000:duration="+
            std::to_string(cue.duration_seconds)+":amplitude=0.30:seed="+std::to_string(seed)});
    }
    args.insert(args.end(),{"-filter_complex_script",filterFile.string(),"-map","[vout]","-map","[aout]",
                            "-metadata","title=VZ Shorts Procedural Style Demo","-metadata","comment="+(options.voice_wav_path.empty()?std::string("NO_MUSIC_SFX_PREVIEW"):std::string("NO_MUSIC_LOCAL_TTS_WHOOSH_CLICK")),
                            "-c:v",options.video_encoder,"-threads","2","-b:v","2400k","-pix_fmt","yuv420p",
                            "-c:a","aac","-b:a","160k","-ar","48000","-ac","2","-shortest","-movflags","+faststart",output.string()});
    const intptr_t result=spawn(args,options.cancel_requested);
    const bool success=result==0 && fs::exists(output) && fs::file_size(output)>1024U;
    fs::remove_all(temp,ec);
    if (!success) { if (error) *error="FFmpeg render failed (exit "+std::to_string(result)+"). Check drawtext, selected H.264 encoder and output permissions."; return false; }
    if (error) error->clear();
    return true;
}

} // namespace vz
