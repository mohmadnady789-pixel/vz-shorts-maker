#include "vz/renderer.hpp"
#include "vz/scene_plan.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#ifdef _WIN32
  #include <windows.h>
#endif
#ifdef _WIN32
  #include <process.h>
#else
  #include <sys/types.h>
  #include <sys/wait.h>
  #include <unistd.h>
#endif

namespace vz {
namespace fs=std::filesystem;
namespace {
std::string escapeFilter(const std::string &input) {
    std::string out;
    for(char c:input) {
        if(c=='\\'||c==':'||c=='\''||c==','||c=='['||c==']') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}
std::string colorValue(std::string value) { if(!value.empty()&&value[0]=='#') value.erase(value.begin()); return "0x"+value; }
std::string wrapText(const std::string &input, std::size_t limit=20U) {
    std::vector<std::string> words; std::string word;
    for(unsigned char c:input) {
        if(c==' '||c=='\t'||c=='\r'||c=='\n') { if(!word.empty()){words.push_back(word);word.clear();} }
        else word.push_back(static_cast<char>(c));
    }
    if(!word.empty())words.push_back(word);
    std::string out,line;
    for(const auto &part:words) {
        const std::size_t proposed=utf8CodepointCount(line)+(line.empty()?0U:1U)+utf8CodepointCount(part);
        if(!line.empty() && proposed>limit) { if(!out.empty())out+='\n'; out+=line; line.clear(); }
        if(!line.empty())line+=' ';
        line+=part;
    }
    if(!line.empty()){if(!out.empty())out+='\n';out+=line;}
    return out;
}
bool writeText(const fs::path &path,const std::string &content) {
    std::ofstream out(path,std::ios::binary); if(!out)return false; out<<wrapText(content); return static_cast<bool>(out);
}
#ifdef _WIN32
intptr_t spawn(const std::vector<std::string> &args) {
    std::vector<std::wstring> wide; wide.reserve(args.size());
    for(const auto &arg:args) {
        const int n=MultiByteToWideChar(CP_UTF8,0,arg.c_str(),-1,nullptr,0);
        if(n<=0) return -1;
        std::wstring value(static_cast<std::size_t>(n),L'\0');
        MultiByteToWideChar(CP_UTF8,0,arg.c_str(),-1,value.data(),n);
        if(!value.empty()&&value.back()==L'\0')value.pop_back();
        wide.push_back(std::move(value));
    }
    std::vector<const wchar_t*> argv; for(const auto &arg:wide)argv.push_back(arg.c_str()); argv.push_back(nullptr);
    return _wspawnvp(_P_WAIT,wide[0].c_str(),argv.data());
}
#else
intptr_t spawn(const std::vector<std::string> &args) {
    pid_t pid=fork();
    if(pid<0)return -1;
    if(pid==0) {
        std::vector<char*> argv; argv.reserve(args.size()+1U);
        for(const auto &arg:args) argv.push_back(const_cast<char*>(arg.c_str()));
        argv.push_back(nullptr); execvp(argv[0],argv.data()); _exit(127);
    }
    int status=0; if(waitpid(pid,&status,0)<0)return -1;
    return WIFEXITED(status)?WEXITSTATUS(status):128;
}
#endif
std::string defaultFont(const std::string &requested) {
    if(!requested.empty())return requested;
#ifdef _WIN32
    const std::vector<std::string> candidates={"C:/Windows/Fonts/arial.ttf","C:/Windows/Fonts/tahoma.ttf"};
#else
    const std::vector<std::string> candidates={"/usr/share/fonts/truetype/noto/NotoSansArabic-Regular.ttf","/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"};
#endif
    for(const auto &candidate:candidates)if(fs::exists(candidate))return candidate;
    return {};
}
}

bool renderShortMp4(const ScenePlan &plan,const StylePack &style,const RenderOptions &options,std::string *error) {
    std::vector<std::string> validation;
    if(!validateScenePlan(plan,&validation)) { if(error)*error="invalid scene plan"; return false; }
    if(plan.style_id!=style.id) { if(error)*error="scene plan does not match selected style"; return false; }
    if(options.width!=1080||options.height!=1920) { if(error)*error="M1 renderer requires 1080x1920 (9:16)"; return false; }
    const std::string font=defaultFont(options.font_path);
    if(font.empty()||!fs::exists(font)) { if(error)*error="Arabic-capable font not found; pass --font with a licensed Cairo/Tajawal/Noto Arabic font"; return false; }
    const fs::path output=fs::absolute(options.output_path);
    std::error_code ec; fs::create_directories(output.parent_path(),ec);
    if(ec) { if(error)*error="cannot create output directory: "+ec.message(); return false; }
    const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path temp=output.parent_path()/(".vzshorts-"+std::to_string(stamp));
    fs::create_directories(temp,ec); if(ec) { if(error)*error="cannot create render workspace"; return false; }
    const double duration=static_cast<double>(std::max(style.duration_min_sec,std::min(style.duration_max_sec,(style.duration_min_sec+style.duration_max_sec)/2)));
    const double segment=duration/static_cast<double>(plan.scenes.size());
    const double scale=static_cast<double>(options.width)/720.0;
    const int boxX=static_cast<int>(std::llround(44.0*scale));
    const int boxY=static_cast<int>(std::llround(390.0*scale));
    const int boxW=static_cast<int>(std::llround(632.0*scale));
    const int boxH=static_cast<int>(std::llround(500.0*scale));
    const int accentX=static_cast<int>(std::llround(90.0*scale));
    const int accentY=static_cast<int>(std::llround(360.0*scale));
    const int accentW=static_cast<int>(std::llround(540.0*scale));
    const int accentH=static_cast<int>(std::llround(8.0*scale));
    const int baseFontSize=static_cast<int>(std::llround(46.0*scale));
    std::ostringstream filters;
    for(std::size_t i=0;i<plan.scenes.size();++i) {
        const fs::path textFile=temp/("scene-"+std::to_string(i+1U)+".txt");
        if(!writeText(textFile,plan.scenes[i].text)) { fs::remove_all(temp,ec); if(error)*error="cannot write scene text file"; return false; }
        const double start=segment*static_cast<double>(i), end=segment*static_cast<double>(i+1U);
        if(i)filters<<',';
        filters<<"drawbox=x="<<boxX<<":y="<<boxY<<":w="<<boxW<<":h="<<boxH<<":color="<<colorValue(style.accent)<<"@0.25:t=fill:enable='between(t,"<<start<<','<<end<<")',";
        filters<<"drawbox=x="<<accentX<<":y="<<accentY<<":w="<<accentW<<":h="<<accentH<<":color="<<colorValue(style.highlight)<<"@1:t=fill:enable='between(t,"<<start<<','<<end<<")',";
        std::string yExpr="(h-text_h)/2";
        std::string alphaExpr="min(1\\,max(0\\,(t-"+std::to_string(start)+")/0.18))";
        std::string sizeExpr=std::to_string(baseFontSize);
        if(plan.scenes[i].anim=="slideUp")
            yExpr="(h-text_h)/2+if(lt(t\\,"+std::to_string(start+0.38)+")\\,("+std::to_string(start+0.38)+"-t)*"+std::to_string(150.0*scale)+"\\,0)";
        else if(plan.scenes[i].anim=="pop")
            sizeExpr=std::to_string(baseFontSize)+"*min(1\\,max(0.45\\,(t-"+std::to_string(start)+")/0.18))";
        else if(plan.scenes[i].anim=="scalePulse")
            sizeExpr=std::to_string(baseFontSize)+"*(0.96+0.04*sin(2*PI*(t-"+std::to_string(start)+")/0.7))";
        else if(plan.scenes[i].anim=="pulse")
            alphaExpr="0.78+0.22*sin(2*PI*(t-"+std::to_string(start)+")/0.8)";
        filters<<"drawtext=fontfile='"<<escapeFilter(font)<<"':textfile='"<<escapeFilter(textFile.string())<<"':text_shaping=1:fontcolor="<<colorValue(style.text_color)<<":fontsize="<<sizeExpr<<":line_spacing="<<static_cast<int>(std::llround(18.0*scale))<<":x=(w-text_w)/2:y="<<yExpr<<":alpha="<<alphaExpr<<":box=1:boxcolor="<<colorValue(style.background)<<"@0.96:boxborderw="<<static_cast<int>(std::llround(30.0*scale))<<":shadowcolor=black@0.45:shadowx="<<static_cast<int>(std::llround(2.0*scale))<<":shadowy="<<static_cast<int>(std::llround(3.0*scale))<<":enable='between(t,"<<start<<','<<end<<")'";
    }
    struct SfxCue { std::string type; double start_seconds; double duration_seconds; };
    std::vector<SfxCue> sfxCues;
    if (style.audio_mode == "voice_with_sfx") {
        for (std::size_t i = 0; i < plan.scenes.size(); ++i) {
            const double sceneStart = segment * static_cast<double>(i);
            if (i > 0U) sfxCues.push_back({"whoosh", std::max(0.0, sceneStart - 0.08), 0.18});
            sfxCues.push_back({"click", std::min(duration - 0.01, sceneStart + 0.06), 0.01});
        }
    }

    const fs::path filterFile=temp/"av-filter.txt";
    {
        std::ofstream out(filterFile);
        out << "[0:v]" << filters.str() << "[vout];\n";
        if (!sfxCues.empty()) {
            out << "[1:a]anull[silence];\n";
            const double whooshVolume = style.sfx_pack == "minimal" ? 0.18 : 0.28;
            const double clickVolume = style.sfx_pack == "minimal" ? 0.07 : 0.12;
            for (std::size_t i = 0; i < sfxCues.size(); ++i) {
                const int inputIndex = static_cast<int>(i) + 2;
                const int delayMs = static_cast<int>(std::llround(sfxCues[i].start_seconds * 1000.0));
                out << "[" << inputIndex << ":a]pan=stereo|c0=c0|c1=c0,";
                if (sfxCues[i].type == "whoosh") {
                    out << "highpass=f=320,lowpass=f=4200,"
                        << "afade=t=in:st=0:d=0.015,afade=t=out:st=0.035:d=0.145,"
                        << "volume=" << whooshVolume << ",";
                } else {
                    out << "highpass=f=4200,lowpass=f=11000,"
                        << "afade=t=out:st=0:d=0.01,volume=" << clickVolume << ",";
                }
                out << "adelay=delays=" << delayMs << "|" << delayMs << ":all=1[sfx" << i << "];\n";
            }
            out << "[silence]";
            for (std::size_t i = 0; i < sfxCues.size(); ++i) out << "[sfx" << i << "]";
            out << "amix=inputs=" << (sfxCues.size() + 1U)
                << ":duration=first:dropout_transition=0:normalize=0,alimiter=limit=0.891[aout];\n";
        }
    }

    std::vector<std::string> args={options.ffmpeg_path,"-hide_banner","-y",
        "-f","lavfi","-i","color=c="+colorValue(style.background)+":s="+std::to_string(options.width)+"x"+std::to_string(options.height)+":r=30:d="+std::to_string(duration)};
    if (!sfxCues.empty()) {
        args.insert(args.end(), {"-f","lavfi","-i","anullsrc=channel_layout=stereo:sample_rate=48000:duration="+std::to_string(duration)});
        for (const auto &cue : sfxCues) {
            args.insert(args.end(), {"-f","lavfi","-i","anoisesrc=color=white:sample_rate=48000:duration="+std::to_string(cue.duration_seconds)+":amplitude=0.30"});
        }
    }
    args.insert(args.end(), {"-filter_complex_script",filterFile.string(),"-map","[vout]"});
    if (!sfxCues.empty()) args.insert(args.end(), {"-map","[aout]","-metadata","title=VZ Shorts SFX (M0)","-metadata","comment=NO_MUSIC_SFX_ONLY_M0"});
    args.insert(args.end(), {"-c:v",options.video_encoder,"-b:v","1800k","-pix_fmt","yuv420p"});
    if (!sfxCues.empty()) args.insert(args.end(), {"-c:a","aac","-b:a","160k","-ar","48000","-ac","2"});
    args.insert(args.end(), {"-shortest","-movflags","+faststart",output.string()});
    const intptr_t result=spawn(args);
    const bool success=result==0&&fs::exists(output)&&fs::file_size(output)>1024U;
    fs::remove_all(temp,ec);
    if(!success) { if(error)*error="FFmpeg render failed (exit "+std::to_string(result)+"). Check that FFmpeg includes drawtext and the selected encoder (default release encoder: libopenh264), and that output path is writable."; return false; }
    if(error)error->clear();
    return true;
}

} // namespace vz
