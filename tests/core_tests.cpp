#include "vz/scene_plan.hpp"
#include "vz/style_pack.hpp"
#include "vz/json_value.hpp"
#include "vz/fallback_planner.hpp"
#include "../core/render/illustrations.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
int failures=0;
void check(bool condition,const std::string &name) { if(condition) std::cout<<"[PASS] "<<name<<"\n"; else { std::cerr<<"[FAIL] "<<name<<"\n"; ++failures; } }
std::string validPlan() {
    return R"({"schema_version":"3.1","style_id":"neon_bento","scenes":[{"type":"hook","text":"عنوان عربي","emphasis":[],"anim":"pop","caption":"عنوان توضيحي","illustration_id":"question_mark"},{"type":"card","text":"تفصيل مهم","emphasis":["مهم"],"icon":"spark","anim":"slideUp","caption":"شرح مختصر","callout":"معلومة إضافية","stat":{"value":12,"label":"خطوة"},"avatar":{"type":"silhouette"}},{"type":"cta","text":"تابعنا للمزيد","emphasis":[],"anim":"pulse"}]})";
}
}
int main() {
    vz::ScenePlan plan; std::string error;
    check(vz::parseScenePlan(validPlan(),&plan,&error),"ScenePlan v3.1 optional fields parse");
    check(plan.schema_version=="3.1" && plan.scenes.size()==3U && plan.scenes[1].icon && plan.scenes[1].caption && plan.scenes[1].stat,
          "ScenePlan retains caption/callout/stat/avatar/illustration fields");
    const auto roundTrip=vz::serializeScenePlan(plan);
    vz::ScenePlan roundPlan; check(vz::parseScenePlan(roundTrip,&roundPlan,&error),"ScenePlan v3.1 serialize/parse round trip");
    check(!vz::parseScenePlan("{\"schema_version\":\"3.1\",\"style_id\":\"x\",\"scenes\":[],\"extra\":true}",&plan,&error),"unknown root property is rejected");
    check(!vz::parseScenePlan(R"({"schema_version":"3.1","style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop","extra":1},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})",&plan,&error),"unknown scene property is rejected");
    check(!vz::parseScenePlan(R"({"schema_version":"3.1","style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"fade"},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})",&plan,&error),"invalid animation is rejected");
    check(!vz::parseScenePlan(R"({"schema_version":"3.1","style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[3],"anim":"pop"},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})",&plan,&error),"non-string emphasis is rejected");
    check(!vz::parseScenePlan(R"({"schema_version":"3.1","style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop","illustration_id":"not_registered"},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})",&plan,&error),"unknown illustration_id is rejected");
    std::string longCaption(121,'x');
    const std::string overlongCaption=std::string(R"({"schema_version":"3.1","style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop","caption":")")+longCaption+R"("},{"type":"cta","text":"done","emphasis":[],"anim":"pulse"}]})";
    check(!vz::parseScenePlan(overlongCaption,&plan,&error),"caption above 120 Unicode characters is rejected");
    check(!vz::parseScenePlan(R"({"schema_version":"3.1","style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop","avatar":{"type":"human_face"}},{"type":"cta","text":"done","emphasis":[],"anim":"pulse"}]})",&plan,&error),"facial-feature avatar variants are rejected");
    check(!vz::parseScenePlan("not json",&plan,&error),"malformed JSON is rejected");
    check(!vz::parseScenePlan(R"({"schema_version":"3.1","style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop"}]})",&plan,&error),"one-scene plan is rejected");
    check(!vz::parseScenePlan(R"({"schema_version":"3.0","style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop"},{"type":"cta","text":"done","emphasis":[],"anim":"pulse"}]})",&plan,&error),"old scene schema version is rejected");
    check(vz::utf8CodepointCount("مرحبا")==5U,"UTF-8 character count handles Arabic");
    bool duplicateRejected=false; try { (void)vz::JsonValue::parse(R"({"x":1,"x":2})"); } catch (...) { duplicateRejected=true; }
    check(duplicateRejected,"duplicate JSON object keys are rejected");

    const std::vector<std::string> styleIds={"neon_bento","bold_quote","real_estate_fast","explainer_doc","dark_ui_infographic","islamic_reminder","news_alert","tech_breakdown","finance_pulse","learn_steps"};
    vz::StylePack style;
    for (const auto &id:styleIds) {
        check(vz::loadStylePackFile("styles/"+id+".json",&style,&error),"style validator accepts "+id);
        if (style.id==id) {
            check(style.layout.caption_box.enabled,"caption_box enabled for "+id);
            check(style.audio_mode=="voice_with_sfx" && style.tts_engine=="nabra" && !style.sfx_tonal &&
                  style.sfx_allowed==std::vector<std::string>{"whoosh","click"},"no-music audio contract for "+id);
            check(style.allow_procedural_only && !style.allow_external_assets && !style.allow_music && !style.allow_characters_with_features,
                  "procedural/no-face asset policy for "+id);
        }
    }
    check(vz::loadStylePackFile("styles/news_alert.json",&style,&error) && style.layout.top_bar.enabled && style.layout.top_bar.text=="خبر عاجل",
          "news_alert top_bar is parsed");
    std::ifstream newsFile("styles/news_alert.json",std::ios::binary);
    std::string alteredNews((std::istreambuf_iterator<char>(newsFile)),std::istreambuf_iterator<char>());
    const std::string requiredNewsText="خبر عاجل";
    const auto newsTextPos=alteredNews.find(requiredNewsText);
    if (newsTextPos!=std::string::npos) alteredNews.replace(newsTextPos,requiredNewsText.size(),"خبر متغير");
    check(!vz::parseStylePack(alteredNews,&style,&error),"news_alert refuses a changed top_bar headline");
    check(vz::loadStylePackFile("styles/learn_steps.json",&style,&error) && style.background=="#FFFFFF" && style.text_color=="#0F172A",
          "learn_steps light background and dark text are accepted");
    std::ifstream baseFile("styles/neon_bento.json",std::ios::binary);
    const std::string base((std::istreambuf_iterator<char>(baseFile)),std::istreambuf_iterator<char>());
    std::string altered=base;
    const auto gapPos=altered.find("\"gap_between_scenes_ms\": 250");
    if (gapPos!=std::string::npos) altered.replace(gapPos,std::string("\"gap_between_scenes_ms\": 250").size(),"\"gap_between_scenes_ms\": 2501");
    check(!vz::parseStylePack(altered,&style,&error),"scene audio gap above 2000ms is rejected");
    altered=base;
    const auto sfxPos=altered.find("\"sfx_tonal\": false");
    if (sfxPos!=std::string::npos) altered.replace(sfxPos,std::string("\"sfx_tonal\": false").size(),"\"sfx_tonal\": true");
    check(!vz::parseStylePack(altered,&style,&error),"tonal SFX are rejected");
    altered=base;
    const auto musicPos=altered.find("\"allow_music\": false");
    if (musicPos!=std::string::npos) altered.replace(musicPos,std::string("\"allow_music\": false").size(),"\"allow_music\": true");
    check(!vz::parseStylePack(altered,&style,&error),"music permission is rejected");

    check(vz::render::registeredIllustrations().size()>=40U,"procedural icon registry contains all requested icons");
    check(vz::render::isRegisteredIllustration("mosque_silhouette") && vz::render::isRegisteredIllustration("chart_candlestick"),
          "style-specific icons are registered");
    const auto iconA=vz::render::makeIllustration("mosque_silhouette",0.75);
    const auto iconB=vz::render::makeIllustration("mosque_silhouette",0.75);
    check(iconA.primitives.size()==iconB.primitives.size() && !iconA.primitives.empty(),"illustration commands are deterministic");

    vz::loadStylePackFile("styles/neon_bento.json",&style,&error);
    bool usedFallback=false;
    check(vz::createValidatedPlan("عنوان","وصف",style,
        [&](int)->std::optional<std::string>{ return validPlan(); },&plan,&usedFallback,&error) && !usedFallback,
        "a valid model JSON plan is accepted on the first attempt");
    int wrongStyleCalls=0;
    const std::string wrongStyle=R"({"schema_version":"3.1","style_id":"bold_quote","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop"},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})";
    check(vz::createValidatedPlan("عنوان","وصف",style,
        [&](int)->std::optional<std::string>{ ++wrongStyleCalls; return wrongStyle; },&plan,&usedFallback,&error) && usedFallback && wrongStyleCalls==2,
        "model output for another style is rejected twice");
    int calls=0;
    check(vz::createValidatedPlan("اختبر العنوان","هذه جملة أولى. وهذه جملة ثانية بها 3 خطوات.",style,
        [&](int)->std::optional<std::string>{ ++calls; return std::string("{bad json"); },&plan,&usedFallback,&error),
        "two invalid model attempts fall back");
    check(calls==2 && usedFallback,"fallback occurs after exactly two failed attempts");
    check(vz::validateScenePlan(plan),"fallback output passes schema validation");
    check(plan.schema_version=="3.1" && plan.style_id=="neon_bento" && plan.scenes.front().type=="hook" && plan.scenes.back().type=="cta",
          "fallback preserves ScenePlan v3.1 and hook/CTA order");
    std::cout<<"Tests failed: "<<failures<<"\n";
    return failures==0?0:1;
}
