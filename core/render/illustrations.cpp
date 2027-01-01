#ifndef VZ_WITH_QT
#include "illustrations.hpp"
#include <algorithm>
#include <array>
#include <map>

namespace vz::render {
namespace {
using P = Primitive;
using K = PrimitiveKind;
P line(double x1,double y1,double x2,double y2,double s=0.035) { return P{K::Line,{{x1,y1},{x2,y2}},s,false}; }
P rect(double x,double y,double w,double h,double s=0.035,bool fill=false) { return P{K::Rectangle,{{x,y},{x+w,y+h}},s,fill}; }
P ellipse(double x,double y,double w,double h,double s=0.035,bool fill=false) { return P{K::Ellipse,{{x,y},{x+w,y+h}},s,fill}; }
P poly(std::initializer_list<Point> points,double s=0.035,bool fill=false) { return P{K::Polygon,std::vector<Point>(points),s,fill}; }
const std::map<std::string,std::vector<P>> &catalog() {
    static const std::map<std::string,std::vector<P>> entries = {
      {"open_book_icon",{line(.08,.36,.48,.48),line(.48,.48,.92,.36),line(.08,.36,.08,.82),line(.92,.36,.92,.82),line(.08,.82,.48,.92),line(.48,.92,.92,.82),line(.48,.48,.48,.92)}},
      {"chart_bar_delta",{line(.12,.88,.12,.14),line(.12,.88,.92,.88),rect(.23,.57,.13,.31,.02,true),rect(.45,.40,.13,.48,.02,true),rect(.67,.20,.13,.68,.02,true)}},
      {"arrow_up",{line(.5,.9,.5,.15),line(.5,.15,.22,.43),line(.5,.15,.78,.43)}},
      {"arrow_down",{line(.5,.1,.5,.85),line(.5,.85,.22,.57),line(.5,.85,.78,.57)}},
      {"question_mark",{poly({{.25,.32},{.28,.18},{.42,.10},{.62,.10},{.77,.22},{.76,.38},{.60,.51},{.5,.60}}),ellipse(.46,.78,.08,.08,.03,true)}},
      {"exclamation_mark",{rect(.44,.10,.12,.57,.02,true),ellipse(.44,.78,.12,.12,.02,true)}},
      {"spark",{line(.5,.06,.5,.94),line(.06,.5,.94,.5),line(.18,.18,.82,.82),line(.82,.18,.18,.82)}},
      {"avatar_silhouette_node",{ellipse(.36,.08,.28,.28,.03,true),poly({{.18,.88},{.22,.58},{.36,.43},{.64,.43},{.78,.58},{.82,.88}},.035,true)}},
      {"rule_card_stack",{rect(.18,.12,.62,.72),rect(.10,.20,.62,.72),line(.22,.38,.60,.38),line(.22,.53,.57,.53),line(.22,.68,.50,.68)}},
      {"window_frame_mock",{rect(.08,.12,.84,.76),line(.08,.30,.92,.30),ellipse(.15,.18,.035,.035,.02,true),ellipse(.24,.18,.035,.035,.02,true),ellipse(.33,.18,.035,.035,.02,true)}},
      {"bookmark_badge",{poly({{.25,.10},{.75,.10},{.75,.88},{.50,.70},{.25,.88}},.04,false)}},
      {"flow_connector_arrow",{line(.10,.50,.82,.50),line(.68,.34,.86,.50),line(.68,.66,.86,.50),ellipse(.05,.42,.16,.16,.035,false)}},
      {"status_check_ring",{ellipse(.12,.12,.76,.76,.05,false),poly({{.28,.52},{.44,.68},{.75,.34}},.06,false)}},
      {"error_alert_frame",{poly({{.5,.08},{.93,.86},{.07,.86}},.04,false),line(.5,.34,.5,.61,.05),ellipse(.46,.70,.08,.08,.03,true)}},
      {"mosque_silhouette",{rect(.12,.58,.76,.29,.02,true),poly({{.28,.58},{.28,.42},{.39,.32},{.50,.28},{.61,.32},{.72,.42},{.72,.58}},.02,true),rect(.12,.17,.08,.70,.02,true),poly({{.12,.17},{.16,.05},{.20,.17}},.02,true),rect(.80,.17,.08,.70,.02,true),poly({{.80,.17},{.84,.05},{.88,.17}},.02,true),rect(.44,.64,.12,.23,.02,false)}},
      {"crescent_moon",{ellipse(.18,.12,.66,.76,.04,false),ellipse(.39,.02,.58,.72,.07,true)}},
      {"prayer_beads",{ellipse(.16,.14,.68,.68,.04,false),ellipse(.27,.25,.46,.46,.02,false),line(.50,.82,.50,.98),ellipse(.44,.91,.12,.08,.02,true)}},
      {"lantern_icon",{line(.34,.12,.66,.12),line(.50,.12,.50,.23),poly({{.25,.25},{.75,.25},{.68,.78},{.32,.78}},.04,false),line(.32,.78,.50,.92),line(.68,.78,.50,.92),line(.38,.32,.38,.70),line(.62,.32,.62,.70)}},
      {"kaaba_silhouette",{rect(.18,.30,.64,.58,.03,true),poly({{.18,.30},{.50,.12},{.82,.30}},.04,false),rect(.18,.44,.64,.10,.02,true),rect(.45,.56,.10,.32,.02,false)}},
      {"breaking_bar",{rect(.05,.25,.90,.50,.04,false),rect(.05,.25,.90,.12,.02,true),line(.15,.62,.85,.62,.05)}},
      {"location_pin",{poly({{.50,.94},{.18,.48},{.18,.30},{.30,.12},{.50,.06},{.70,.12},{.82,.30},{.82,.48}},.04,false),ellipse(.40,.26,.20,.20,.035,false)}},
      {"clock_icon",{ellipse(.12,.12,.76,.76,.04,false),line(.50,.28,.50,.52),line(.50,.52,.70,.65)}},
      {"alert_triangle",{poly({{.50,.08},{.94,.88},{.06,.88}},.05,false),line(.50,.34,.50,.60,.05),ellipse(.46,.70,.08,.08,.03,true)}},
      {"broadcast_antenna",{line(.50,.32,.50,.90,.04),line(.32,.90,.68,.90,.04),ellipse(.40,.10,.20,.20,.03,false),poly({{.18,.17},{.06,.37},{.18,.57}},.035,false),poly({{.82,.17},{.94,.37},{.82,.57}},.035,false)}},
      {"chip_cpu",{rect(.24,.24,.52,.52,.05,false),rect(.37,.37,.26,.26,.03,false),line(.35,.06,.35,.24),line(.50,.06,.50,.24),line(.65,.06,.65,.24),line(.35,.76,.35,.94),line(.50,.76,.50,.94),line(.65,.76,.65,.94),line(.06,.35,.24,.35),line(.06,.50,.24,.50),line(.06,.65,.24,.65),line(.76,.35,.94,.35),line(.76,.50,.94,.50),line(.76,.65,.94,.65)}},
      {"battery_meter",{rect(.08,.25,.78,.50,.04,false),rect(.86,.39,.08,.22,.02,true),rect(.16,.33,.15,.34,.01,true),rect(.35,.33,.15,.34,.01,true)}},
      {"screen_display",{rect(.10,.08,.80,.66,.04,false),line(.50,.74,.50,.88),line(.28,.90,.72,.90,.04),line(.20,.20,.80,.20),line(.20,.34,.64,.34)}},
      {"spec_table_visual",{rect(.10,.10,.80,.80,.025,false),line(.10,.36,.90,.36),line(.10,.62,.90,.62),line(.42,.10,.42,.90),line(.66,.10,.66,.90)}},
      {"rating_stars",{poly({{.20,.16},{.28,.38},{.50,.40},{.33,.55},{.38,.80},{.20,.66},{.02,.80},{.08,.55},{.00,.40},{.15,.38}},.03,true),poly({{.58,.16},{.66,.38},{.88,.40},{.71,.55},{.76,.80},{.58,.66},{.40,.80},{.46,.55},{.38,.40},{.53,.38}},.03,true)}},
      {"cable_connector",{line(.10,.50,.34,.50,.06),line(.34,.50,.55,.28,.05),line(.55,.28,.78,.28,.05),rect(.75,.18,.16,.20,.03,false),line(.82,.18,.82,.08),line(.91,.18,.91,.08)}},
      {"currency_coin",{ellipse(.12,.12,.76,.76,.05,false),line(.40,.28,.60,.28),line(.50,.20,.50,.80),poly({{.38,.38},{.65,.38},{.65,.50},{.35,.50},{.35,.64},{.63,.64}},.04,false)}},
      {"chart_candlestick",{line(.10,.88,.90,.88),line(.24,.16,.24,.76,.04),rect(.16,.38,.16,.23,.02,true),line(.50,.08,.50,.82,.04),rect(.42,.24,.16,.34,.02,true),line(.76,.20,.76,.90,.04),rect(.68,.42,.16,.30,.02,true)}},
      {"up_arrow_trend",{poly({{.08,.76},{.34,.55},{.51,.66},{.86,.20}},.06,false),poly({{.62,.20},{.86,.20},{.86,.44}},.06,false)}},
      {"down_arrow_trend",{poly({{.08,.20},{.34,.42},{.51,.31},{.86,.78}},.06,false),poly({{.62,.78},{.86,.78},{.86,.54}},.06,false)}},
      {"bank_building",{poly({{.08,.34},{.50,.08},{.92,.34}},.04,false),rect(.12,.34,.76,.10,.02,true),rect(.18,.46,.10,.35,.02,false),rect(.40,.46,.10,.35,.02,false),rect(.62,.46,.10,.35,.02,false),rect(.08,.82,.84,.08,.02,true)}},
      {"wallet_icon",{rect(.10,.26,.80,.58,.04,false),rect(.55,.42,.35,.22,.04,false),ellipse(.66,.50,.06,.06,.02,true),line(.18,.18,.76,.18)}},
      {"step_badge",{ellipse(.10,.10,.80,.80,.05,false),line(.30,.51,.45,.67,.05),line(.45,.67,.72,.34,.05)}},
      {"checklist_tick",{rect(.18,.10,.66,.80,.03,false),rect(.29,.25,.12,.12,.02,false),poly({{.31,.30},{.35,.35},{.40,.24}},.02,false),line(.48,.31,.72,.31),rect(.29,.53,.12,.12,.02,false),line(.48,.59,.72,.59),line(.30,.78,.70,.78)}},
      {"lightbulb_icon",{ellipse(.27,.08,.46,.52,.04,false),line(.37,.63,.63,.63,.04),line(.38,.73,.62,.73,.04),line(.40,.82,.60,.82,.04),line(.50,.02,.50,.12),line(.10,.28,.22,.34),line(.78,.34,.90,.28)}},
      {"pencil_note",{poly({{.20,.78},{.30,.50},{.72,.10},{.88,.26},{.46,.68}},.04,false),line(.20,.78,.46,.68),line(.20,.78,.23,.68),line(.14,.90,.86,.90)}},
      {"target_goal",{ellipse(.12,.12,.76,.76,.04,false),ellipse(.29,.29,.42,.42,.04,false),ellipse(.44,.44,.12,.12,.03,true),line(.50,.50,.88,.12,.04)}},
      {"step_number_badge",{ellipse(.10,.10,.80,.80,.05,false),line(.42,.30,.58,.20,.04),line(.58,.20,.58,.80,.04),line(.42,.80,.68,.80,.04)}}
    };
    return entries;
}
}
const std::vector<std::string> &registeredIllustrations() {
    static const std::vector<std::string> ids = [] { std::vector<std::string> out; for (const auto &entry : catalog()) out.push_back(entry.first); return out; }();
    return ids;
}
bool isRegisteredIllustration(const std::string &id) { return catalog().find(id) != catalog().end(); }
Illustration makeIllustration(const std::string &id, double progress) {
    Illustration result; result.id = id;
    const auto found = catalog().find(id);
    if (found == catalog().end()) return result;
    const double amount = std::clamp(progress,0.0,1.0);
    if (amount <= 0.0) return result;
    result.primitives = found->second;
    for (auto &primitive : result.primitives) {
        for (auto &point : primitive.points) point.y = 0.5 + (point.y - 0.5) * amount;
    }
    return result;
}
} // namespace vz::render
#endif
