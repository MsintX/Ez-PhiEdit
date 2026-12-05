#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>
namespace Ez::PhiEdit::Core{
enum class JudgementGrade{None,Perfect,Good,Bad,Miss,Fake,AlreadyHit};
struct JudgementWindow{double perfectEarly,perfectLate,goodEarly,goodLate,badEarly,badLate;};
struct JudgementNote{int type{1};double startSeconds{0},endSeconds{0};bool fake{false},hit{false},missed{false},holdJudged{false},prejudged{false};double hitSeconds{std::numeric_limits<double>::quiet_NaN()};};
struct JudgementStats{std::uint32_t perfect{0},good{0},bad{0},miss{0},combo{0};double score{0};bool allPerfect{true},fullCombo{true};};
inline JudgementWindow GetJudgementWindow(int t){if(t==2)return{.08,.08,.16,.16,.16,.16};if(t==3||t==4)return{.18,.18,.18,.18,.18,.18};return{.08,.08,.16,.16,.18,.18};}
inline JudgementGrade JudgeDelta(int type,double target,double hit){auto w=GetJudgementWindow(type);double d=target-hit;if(d>=-w.perfectEarly&&d<=w.perfectLate)return JudgementGrade::Perfect;if(d>=-w.goodEarly&&d<=w.goodLate)return JudgementGrade::Good;if(d>=-w.badEarly&&d<=w.badLate)return JudgementGrade::Bad;return JudgementGrade::None;}
class JudgementEngine final{
 std::vector<JudgementNote> m_notes;JudgementStats m_stats{};double m_last=-std::numeric_limits<double>::infinity();std::uint32_t m_real{0};
 void Recalculate(double sec){JudgementStats s{};for(auto const&n:m_notes){if(n.fake)continue;auto g=n.hit?JudgeDelta(n.type,n.startSeconds,n.hitSeconds):JudgementGrade::None;if(n.type==2&&n.hit&&!n.holdJudged)continue;if(g==JudgementGrade::Perfect)++s.perfect;else if(g==JudgementGrade::Good){++s.good;s.allPerfect=false;}else if(g==JudgementGrade::Bad){++s.bad;s.allPerfect=false;s.fullCombo=false;}else if(n.missed){++s.miss;s.allPerfect=false;s.fullCombo=false;}}
 std::vector<std::pair<double,bool>> t;for(auto const&n:m_notes){if(n.fake)continue;if(n.missed)t.push_back({n.startSeconds+GetJudgementWindow(n.type).badLate,false});else if(n.hit){auto g=JudgeDelta(n.type,n.startSeconds,n.hitSeconds);if(n.type==2){if(n.holdJudged)t.push_back({n.endSeconds-.22,g==JudgementGrade::Perfect||g==JudgementGrade::Good});}else t.push_back({n.hitSeconds,g==JudgementGrade::Perfect||g==JudgementGrade::Good});}}
 std::sort(t.begin(),t.end(),[](auto const&a,auto const&b){return a.first<b.first;});for(auto const&v:t){if(v.first>sec)break;s.combo=v.second?s.combo+1:0;}s.score=m_real?((s.perfect+s.good*.65)/m_real)*1000000.0:0;m_stats=s;}
public:void Reset(std::vector<JudgementNote> n){m_notes=std::move(n);m_stats={};m_last=-std::numeric_limits<double>::infinity();m_real=0;for(auto const&v:m_notes)if(!v.fake)++m_real;}
 const JudgementStats&Stats()const{return m_stats;}const std::vector<JudgementNote>&Notes()const{return m_notes;}
 JudgementGrade Hit(std::size_t i,double sec){if(i>=m_notes.size())return JudgementGrade::None;auto&n=m_notes[i];if(n.fake)return JudgementGrade::Fake;if(n.hit)return JudgementGrade::AlreadyHit;auto g=JudgeDelta(n.type,n.startSeconds,sec);if(g==JudgementGrade::None)return g;n.hit=true;n.hitSeconds=sec;if(n.type!=2)n.holdJudged=true;Recalculate(sec);return g;}
 JudgementGrade HitNearest(double sec,std::size_t*index=nullptr){std::size_t best=static_cast<std::size_t>(-1);double dist=std::numeric_limits<double>::max();for(std::size_t i=0;i<m_notes.size();++i){auto const&n=m_notes[i];if(n.fake||n.hit||n.missed)continue;double d=std::abs(n.startSeconds-sec);if(d<dist&&JudgeDelta(n.type,n.startSeconds,sec)!=JudgementGrade::None){best=i;dist=d;}}if(index)*index=best;return best==static_cast<std::size_t>(-1)?JudgementGrade::None:Hit(best,sec);}
 void PointerMove(bool down,bool keyboard){for(auto&n:m_notes)if(!n.fake&&!n.hit&&!n.missed&&(n.type==3||n.type==4)&&(down||keyboard))n.prejudged=true;}
 void Tick(double sec,bool autoplay=false){if(sec<m_last){for(auto&n:m_notes){if(std::isfinite(n.hitSeconds)&&sec<n.hitSeconds){n.hit=false;n.hitSeconds=std::numeric_limits<double>::quiet_NaN();n.holdJudged=false;}if(sec<n.startSeconds)n.missed=false;if(sec<n.endSeconds-.22)n.holdJudged=false;}Recalculate(sec);}m_last=sec;
 for(auto&n:m_notes){if(n.fake||n.hit||n.missed)continue;if(autoplay&&sec>=n.startSeconds){n.hit=true;n.hitSeconds=n.startSeconds;if(n.type!=2||sec>=n.endSeconds-.22)n.holdJudged=true;continue;}auto w=GetJudgementWindow(n.type);if(sec>n.startSeconds+w.badLate){n.missed=true;continue;}if((n.type==3||n.type==4)&&n.prejudged&&sec>=n.startSeconds){n.hit=true;n.hitSeconds=sec;n.holdJudged=true;}}
 for(auto&n:m_notes)if(n.type==2&&n.hit&&!n.holdJudged&&sec>=n.endSeconds-.22)n.holdJudged=true;Recalculate(sec);}
 void ResetJudgements(){for(auto&n:m_notes){n.hit=n.missed=n.holdJudged=n.prejudged=false;n.hitSeconds=std::numeric_limits<double>::quiet_NaN();}m_stats={};m_last=-std::numeric_limits<double>::infinity();}
};
}
