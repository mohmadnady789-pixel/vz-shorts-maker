#include "vz/renderer.hpp"
#include "vz/scene_plan.hpp"
#include "vz/style_pack.hpp"
#include "vz/fallback_planner.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs=std::filesystem;
namespace {
void help() {
    std::cout << "VZ Shorts Maker M0 CLI\n"
              << "Usage: vz-shorts --title TEXT --desc TEXT --style STYLE_ID --out FILE.mp4 [options]\n"
              << "Options: --styles DIR --ffmpeg PATH --font PATH --vcodec NAME --plan-only --help\n";
}
}
int main(int argc,char **argv) {
    std::string title,desc,styleId,outPath,stylesDir="styles",ffmpeg="ffmpeg",font,vcodec="libopenh264";
    bool planOnly=false;
    for(int i=1;i<argc;++i) {
        const std::string arg=argv[i];
        auto next=[&]() -> std::string { if(i+1>=argc) { std::cerr<<"Missing value after "<<arg<<"\n"; std::exit(2); } return argv[++i]; };
        if(arg=="--title")title=next(); else if(arg=="--desc")desc=next(); else if(arg=="--style")styleId=next();
        else if(arg=="--out")outPath=next(); else if(arg=="--styles")stylesDir=next(); else if(arg=="--ffmpeg")ffmpeg=next();
        else if(arg=="--font")font=next(); else if(arg=="--vcodec")vcodec=next(); else if(arg=="--plan-only")planOnly=true; else if(arg=="--help"||arg=="-h"){help();return 0;}
        else { std::cerr<<"Unknown option: "<<arg<<"\n"; help(); return 2; }
    }
    if(title.empty()||desc.empty()||styleId.empty()||outPath.empty()) { help(); return 2; }
    vz::StylePack style; std::string error;
    const fs::path stylePath=fs::path(stylesDir)/(styleId+".json");
    if(!vz::loadStylePackFile(stylePath.string(),&style,&error)) { std::cerr<<"Style error: "<<error<<"\n"; return 3; }
    vz::ScenePlan plan; bool usedFallback=false;
    // M0 has no local Qwen runtime yet. Passing no generator selects the explicit
    // schema-validated fallback path; M1 wires the two-attempt local model runner.
    if(!vz::createValidatedPlan(title,desc,style,{},&plan,&usedFallback,&error)) { std::cerr<<"Plan error: "<<error<<"\n"; return 4; }
    const std::string planJson=vz::serializeScenePlan(plan,2);
    if(planOnly) { std::cout<<planJson<<"\n"; return 0; }
    vz::RenderOptions options; options.output_path=outPath; options.ffmpeg_path=ffmpeg; options.font_path=font; options.video_encoder=vcodec;
    if(!vz::renderShortMp4(plan,style,options,&error)) { std::cerr<<"Render error: "<<error<<"\n"; return 5; }
    std::cout<<"Created: "<<fs::absolute(outPath).string()<<"\n"
             <<"Size: "<<fs::file_size(outPath)<<" bytes\n"
             <<"Ratio: 9:16 (720x1280), FPS: 30\n"
             <<"Planner: Rule-Based fallback (Qwen integration is M1)\n"
             <<"Audio: procedural SFX only (Arabic TTS is planned for M1)\n";
    return 0;
}
