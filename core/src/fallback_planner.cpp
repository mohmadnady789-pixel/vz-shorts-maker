#include "vz/fallback_planner.hpp"
#include "vz/json_value.hpp"
#include <algorithm>
#include <cctype>
#include <regex>
#include <sstream>

namespace vz {
namespace {
std::string trim(const std::string &s) {
    const auto first=s.find_first_not_of(" \t\r\n"); if (first==std::string::npos) return {};
    const auto last=s.find_last_not_of(" \t\r\n"); return s.substr(first,last-first+1U);
}
std::vector<std::string> words(const std::string &text) {
    std::vector<std::string> out; std::string current;
    for (unsigned char c : text) {
        if (c <= 0x20U || c==',' || c==';' || c=='.' || c=='!' || c=='?' || c==':' ) {
            if (!current.empty()) { out.push_back(current); current.clear(); }
        } else current.push_back(static_cast<char>(c));
    }
    if (!current.empty()) out.push_back(current);
    return out;
}
std::string joinLimited(const std::vector<std::string> &tokens, std::size_t begin, std::size_t count) {
    std::string out;
    const std::size_t end=std::min(tokens.size(),begin+count);
    for (std::size_t i=begin;i<end;++i) { if (!out.empty()) out+=' '; out+=tokens[i]; }
    while (utf8CodepointCount(out)>80U && !out.empty()) { const auto pos=out.find_last_of(' '); if(pos==std::string::npos) { out.resize(0); break; } out.resize(pos); }
    return out;
}
bool hasDigit(const std::string &s) { return s.find_first_of("0123456789١٢٣٤٥٦٧٨٩")!=std::string::npos; }
std::vector<std::string> splitSentences(const std::string &text) {
    std::string normalized=text;
    const auto replaceAll=[&](const std::string &from,const std::string &to) {
        std::size_t pos=0; while((pos=normalized.find(from,pos))!=std::string::npos) { normalized.replace(pos,from.size(),to); pos+=to.size(); }
    };
    replaceAll("؟", "?"); replaceAll("؛", ";"); replaceAll("،", ",");
    std::vector<std::string> result; std::string current;
    for (unsigned char c : normalized) {
        if (c=='.'||c=='!'||c=='?'||c==';'||c=='\n'||c=='\r') { const auto t=trim(current); if(!t.empty()) result.push_back(t); current.clear(); }
        else current.push_back(static_cast<char>(c));
    }
    const auto t=trim(current); if(!t.empty()) result.push_back(t);
    return result;
}
}

ScenePlan makeRuleBasedFallbackPlan(const std::string &title, const std::string &description, const StylePack &style) {
    ScenePlan plan; plan.style_id=style.id;
    const auto titleWords=words(title);
    std::string hook=joinLimited(titleWords,0,static_cast<std::size_t>(style.hook_max_words));
    if(hook.empty()) {
        const std::string cleaned=trim(title);
        hook=cleaned.empty()?"Shorts":cleaned;
        std::size_t end=0, count=0;
        while(end<hook.size() && count<80U) { const unsigned char c=static_cast<unsigned char>(hook[end]); std::size_t bytes=(c&0x80U)==0U?1U:((c&0xE0U)==0xC0U?2U:((c&0xF0U)==0xE0U?3U:4U)); end=std::min(hook.size(),end+bytes); ++count; }
        if(end<hook.size()) hook=hook.substr(0,end);
    }
    plan.scenes.push_back(Scene{"hook",hook,{},std::nullopt,"pop"});

    std::vector<std::string> chunks;
    for(const auto &sentence:splitSentences(description)) {
        const auto tokens=words(sentence);
        for(std::size_t i=0;i<tokens.size();i+=static_cast<std::size_t>(style.card_max_words)) {
            const std::string chunk=joinLimited(tokens,i,static_cast<std::size_t>(style.card_max_words));
            if(!chunk.empty()) chunks.push_back(chunk);
        }
    }
    if(chunks.empty()) {
        const auto tokens=words(description);
        if(!tokens.empty()) chunks.push_back(joinLimited(tokens,0,static_cast<std::size_t>(style.card_max_words)));
    }
    if(chunks.empty()) chunks.push_back("اكتشف الفكرة خطوة بخطوة");
    const int desired=std::max(2,style.cards_min);
    while(static_cast<int>(chunks.size())<desired && chunks.size()<10U) {
        const std::string filler = chunks.size()==0U ? "ابدأ بخطوة بسيطة" : "استمر وطبّق النصيحة";
        chunks.push_back(filler);
    }
    const std::size_t available=10U; // hook + up to 10 content scenes + CTA <= 12
    for(std::size_t i=0;i<chunks.size() && i<available;++i) {
        std::vector<std::string> emphasis;
        if(hasDigit(chunks[i])) emphasis.push_back(chunks[i]);
        const std::string type=hasDigit(chunks[i])?"highlight":"card";
        plan.scenes.push_back(Scene{type,chunks[i],std::move(emphasis),std::nullopt,(i%2U==0U?"slideUp":"pop")});
    }
    plan.scenes.push_back(Scene{"cta",style.cta_text_default,{},std::nullopt,"pulse"});
    if(plan.scenes.size()>12U) plan.scenes.resize(12U);
    return plan;
}

bool createValidatedPlan(const std::string &title,const std::string &description,const StylePack &style,
                         const PlanGenerator &generator,ScenePlan *plan,bool *used_fallback,std::string *error) {
    if(!plan) { if(error)*error="plan output pointer is null"; return false; }
    std::string lastError;
    if(generator) {
        for(int attempt=1;attempt<=2;++attempt) {
            const auto raw=generator(attempt);
            if(!raw) { lastError="model returned no output"; continue; }
            ScenePlan candidate;
            if(parseScenePlan(*raw,&candidate,&lastError) && candidate.style_id==style.id) {
                *plan=std::move(candidate); if(used_fallback)*used_fallback=false; if(error)error->clear(); return true;
            }
            if(candidate.style_id!=style.id && lastError.empty()) lastError="model plan style_id does not match selected style";
        }
    }
    ScenePlan fallback=makeRuleBasedFallbackPlan(title,description,style);
    std::vector<std::string> errors;
    if(!validateScenePlan(fallback,&errors)) {
        if(error) { *error="fallback plan failed validation: "; for(const auto &e:errors)*error+=e+"; "; }
        return false;
    }
    *plan=std::move(fallback); if(used_fallback)*used_fallback=true; if(error)error->clear(); return true;
}

} // namespace vz
