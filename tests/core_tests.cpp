#include "vz/scene_plan.hpp"
#include "vz/style_pack.hpp"
#include "vz/json_value.hpp"
#include "vz/fallback_planner.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
int failures=0;
void check(bool condition,const std::string &name) { if(condition) std::cout<<"[PASS] "<<name<<"\n"; else { std::cerr<<"[FAIL] "<<name<<"\n"; ++failures; } }
std::string validPlan() { return R"({"style_id":"neon_bento","scenes":[{"type":"hook","text":"عنوان عربي","emphasis":[],"anim":"pop"},{"type":"card","text":"تفصيل مهم","emphasis":["مهم"],"icon":"spark","anim":"slideUp"},{"type":"cta","text":"تابعنا للمزيد","emphasis":[],"anim":"pulse"}]})"; }
}
int main() {
    vz::ScenePlan plan; std::string error;
    check(vz::parseScenePlan(validPlan(),&plan,&error),"valid Arabic plan parses");
    check(plan.scenes.size()==3U && plan.scenes[1].icon.has_value(),"scene fields are retained");
    const auto roundTrip=vz::serializeScenePlan(plan);
    vz::ScenePlan roundPlan; check(vz::parseScenePlan(roundTrip,&roundPlan,&error),"serialize/parse round trip");
    check(!vz::parseScenePlan("{\"style_id\":\"x\",\"scenes\":[],\"extra\":true}",&plan,&error),"unknown root property is rejected");
    check(!vz::parseScenePlan(R"({"style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop","extra":1},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})",&plan,&error),"unknown scene property is rejected");
    check(!vz::parseScenePlan(R"({"style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"fade"},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})",&plan,&error),"invalid animation is rejected");
    check(!vz::parseScenePlan(R"({"style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[3],"anim":"pop"},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})",&plan,&error),"non-string emphasis is rejected");
    check(!vz::parseScenePlan("not json",&plan,&error),"malformed JSON is rejected");
    check(!vz::parseScenePlan(R"({"style_id":"x","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop"}]})",&plan,&error),"one-scene plan is rejected");
    std::string longText(81,'x');
    const std::string overlong=std::string(R"({"style_id":"x","scenes":[{"type":"hook","text":"")")+longText+R"(","emphasis":[],"anim":"pop"},{"type":"cta","text":"done","emphasis":[],"anim":"pulse"}]})";
    check(!vz::parseScenePlan(overlong,&plan,&error),"scene text over 80 characters is rejected");
    check(vz::utf8CodepointCount("مرحبا") == 5U,"UTF-8 character count handles Arabic");
    const auto escapedUnicode=vz::JsonValue::parse(R"("\uD83D\uDE80")");
    check(escapedUnicode.isString() && vz::utf8CodepointCount(escapedUnicode.asString())==1U,"JSON surrogate pair decodes to one Unicode codepoint");
    bool duplicateRejected=false; try { (void)vz::JsonValue::parse(R"({"x":1,"x":2})"); } catch (...) { duplicateRejected=true; }
    check(duplicateRejected,"duplicate JSON object keys are rejected");

    vz::StylePack style;
    check(vz::loadStylePackFile("styles/neon_bento.json",&style,&error),"neon_bento style pack loads");
    check(style.id=="neon_bento" && style.fps==30 && style.duration_min_sec==12,"style values are parsed");
    check(style.audio_mode=="voice_with_sfx" && style.sfx_pack=="subtle" && style.gap_between_scenes_ms==250,
          "style audio defaults to voice_with_sfx, subtle SFX, and a 250ms scene gap");
    check(vz::loadStylePackFile("styles/bold_quote.json",&style,&error),"bold_quote style pack loads");
    check(vz::loadStylePackFile("styles/real_estate_fast.json",&style,&error),"real_estate_fast style pack loads");
    std::string invalidStyle=R"({"id":"bad/path","name":"bad","version":1,"ratio":"16:9","fps":30,"duration_target_sec":[12,25],"theme":{"bg":"#000000","text":"#FFFFFF","accent":"#111111","highlight":"#FFFF00","font_family":"Cairo"},"rules":{"hook_max_words":7,"card_max_words":12,"cards_count":[3,4],"cta_text_default":"تابعنا","emphasis_on":[]},"audio":{"mode":"voice_with_sfx","sfx_pack":"subtle","gap_between_scenes_ms":250},"renderer":"r"})";
    check(!vz::parseStylePack(invalidStyle,&style,&error),"unsafe style id and incorrect ratio are rejected");
    const std::string legacyMusicStyle=R"({"id":"legacy","name":"legacy","version":1,"ratio":"9:16","fps":30,"duration_target_sec":[12,25],"theme":{"bg":"#000000","text":"#FFFFFF","accent":"#111111","highlight":"#FFFF00","font_family":"Cairo"},"rules":{"hook_max_words":7,"card_max_words":12,"cards_count":[3,4],"cta_text_default":"تابعنا","emphasis_on":[]},"audio":{"mode":"voice_with_sfx","sfx_pack":"subtle","gap_between_scenes_ms":250,"music_preset":"old"},"renderer":"r"})";
    check(!vz::parseStylePack(legacyMusicStyle,&style,&error) && error.find("unsupported audio property")!=std::string::npos,
          "legacy music fields are rejected from StylePack audio");
    const std::string invalidAudioMode=R"({"id":"legacy","name":"legacy","version":1,"ratio":"9:16","fps":30,"duration_target_sec":[12,25],"theme":{"bg":"#000000","text":"#FFFFFF","accent":"#111111","highlight":"#FFFF00","font_family":"Cairo"},"rules":{"hook_max_words":7,"card_max_words":12,"cards_count":[3,4],"cta_text_default":"تابعنا","emphasis_on":[]},"audio":{"mode":"music","sfx_pack":"subtle","gap_between_scenes_ms":250},"renderer":"r"})";
    check(!vz::parseStylePack(invalidAudioMode,&style,&error),"unsupported audio modes are rejected");
    const std::string validVoiceOnlyStyle=R"({"id":"voice_only","name":"voice only","version":1,"ratio":"9:16","fps":30,"duration_target_sec":[12,25],"theme":{"bg":"#000000","text":"#FFFFFF","accent":"#111111","highlight":"#FFFF00","font_family":"Cairo"},"rules":{"hook_max_words":7,"card_max_words":12,"cards_count":[3,4],"cta_text_default":"تابعنا","emphasis_on":[]},"audio":{"mode":"voice_only","sfx_pack":"minimal","gap_between_scenes_ms":0},"renderer":"r"})";
    check(vz::parseStylePack(validVoiceOnlyStyle,&style,&error) && style.audio_mode=="voice_only",
          "voice_only audio mode is accepted");
    const std::string invalidGapStyle=R"({"id":"voice_only","name":"voice only","version":1,"ratio":"9:16","fps":30,"duration_target_sec":[12,25],"theme":{"bg":"#000000","text":"#FFFFFF","accent":"#111111","highlight":"#FFFF00","font_family":"Cairo"},"rules":{"hook_max_words":7,"card_max_words":12,"cards_count":[3,4],"cta_text_default":"تابعنا","emphasis_on":[]},"audio":{"mode":"voice_only","sfx_pack":"minimal","gap_between_scenes_ms":2501},"renderer":"r"})";
    check(!vz::parseStylePack(invalidGapStyle,&style,&error),"scene audio gap above the supported range is rejected");

    vz::loadStylePackFile("styles/neon_bento.json",&style,&error);
    bool usedFallback=false;
    check(vz::createValidatedPlan("عنوان","وصف",style,
        [&](int)->std::optional<std::string>{ return validPlan(); },&plan,&usedFallback,&error) && !usedFallback,
        "a valid model JSON plan is accepted on the first attempt");
    int wrongStyleCalls=0;
    check(vz::createValidatedPlan("عنوان","وصف",style,
        [&](int)->std::optional<std::string>{ ++wrongStyleCalls; return std::string(R"({"style_id":"bold_quote","scenes":[{"type":"hook","text":"x","emphasis":[],"anim":"pop"},{"type":"cta","text":"x","emphasis":[],"anim":"pulse"}]})"); },&plan,&usedFallback,&error) && usedFallback && wrongStyleCalls==2,
        "model output for another style is rejected twice");
    int calls=0;
    check(vz::createValidatedPlan("اختبر العنوان","هذه جملة أولى. وهذه جملة ثانية بها 3 خطوات.",style,
        [&](int)->std::optional<std::string>{ ++calls; return std::string("{bad json"); },&plan,&usedFallback,&error),
        "two invalid model attempts fall back");
    check(calls==2 && usedFallback,"fallback occurs after exactly two failed attempts");
    check(vz::validateScenePlan(plan),"fallback output passes schema validation");
    check(plan.style_id=="neon_bento" && plan.scenes.front().type=="hook" && plan.scenes.back().type=="cta","fallback preserves style and hook/CTA order");
    std::cout<<"Tests failed: "<<failures<<"\n";
    return failures==0?0:1;
}
