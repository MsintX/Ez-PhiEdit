#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>
#include "RpeModel.h"
namespace Ez::PhiEdit::Core{
enum class JudgementGrade{None,Perfect,Good,Bad,Miss,Fake,AlreadyHit};
struct JudgementNote{int type{1};double startSeconds{0},endSeconds{0};bool fake{false},hit{false},missed{false},holdJudged{false},prejudged{false};double hitSeconds{std::numeric_limits<double>::quiet_NaN()};double x{0},y{0},direction{0},judgeRadius{18};bool pointerHeld{false};};
struct JudgementStats{std::uint32_t perfect{0},good{0},bad{0},miss{0},combo{0};double score{0};bool allPerfect{true},fullCombo{true};};
inline JudgementWindow GetJudgementWindow(int type){
 const JudgementRule rule{};
 if(type==2)return rule.hold;
 if(type==3)return rule.flick;
 if(type==4)return rule.drag;
 return rule.tap;
}
inline JudgementGrade JudgeDelta(int type,double target,double hit){
 const auto w=GetJudgementWindow(type);
 const double delta=target-hit;
 if(delta>=w.perfect[0]&&delta<=w.perfect[1])return JudgementGrade::Perfect;
 if(delta>=w.good[0]&&delta<=w.good[1])return JudgementGrade::Good;
 if(delta>=w.bad[0]&&delta<=w.bad[1])return JudgementGrade::Bad;
 return JudgementGrade::None;
}
inline double PointToLineDistance(double px,double py,double dir,double qx,double qy){const double vx=std::sin(dir),vy=std::cos(dir),dx=qx-px,dy=qy-py;return std::abs(dx*vy-dy*vx);}
inline bool SegmentCrossesLineWithinDistance(double x1,double y1,double x2,double y2,double lx,double ly,double angle,double maxDistance){
 if(maxDistance<0)return false;const double A=std::cos(angle),B=-std::sin(angle),C=-(A*lx+B*ly);
 const double v1=A*x1+B*y1+C,v2=A*x2+B*y2+C,d=v2-v1;
 if(std::abs(d)<1e-12)return std::abs(v1)<=maxDistance;
 const double t=-v1/d;double minimum=std::min(std::abs(v1),std::abs(v2));if(t>=0&&t<=1)minimum=0;return minimum<=maxDistance;
}
class JudgementEngine final{
 std::vector<JudgementNote> m_notes;JudgementStats m_stats{};double m_last=-std::numeric_limits<double>::infinity();std::uint32_t m_real{0};
 void Recalculate(double sec){JudgementStats s{};for(auto const&n:m_notes){if(n.fake)continue;auto g=n.hit?JudgeDelta(n.type,n.startSeconds,n.hitSeconds):JudgementGrade::None;if(n.type==2&&n.hit&&!n.holdJudged)continue;if(g==JudgementGrade::Perfect)++s.perfect;else if(g==JudgementGrade::Good){++s.good;s.allPerfect=false;}else if(g==JudgementGrade::Bad){++s.bad;s.allPerfect=false;s.fullCombo=false;}else if(n.missed){++s.miss;s.allPerfect=false;s.fullCombo=false;}}
 std::vector<std::pair<double,bool>> t;for(auto const&n:m_notes){if(n.fake)continue;if(n.missed)t.push_back({n.startSeconds+GetJudgementWindow(n.type).bad[1],false});else if(n.hit){auto g=JudgeDelta(n.type,n.startSeconds,n.hitSeconds);if(n.type==2){if(n.holdJudged)t.push_back({n.endSeconds-.22,g==JudgementGrade::Perfect||g==JudgementGrade::Good});}else t.push_back({n.hitSeconds,g==JudgementGrade::Perfect||g==JudgementGrade::Good});}}
 std::sort(t.begin(),t.end(),[](auto const&a,auto const&b){return a.first<b.first;});for(auto const&v:t){if(v.first>sec)break;s.combo=v.second?s.combo+1:0;}s.score=m_real?((s.perfect+s.good*.65)/m_real)*1000000.0:0;m_stats=s;}
public:void Reset(std::vector<JudgementNote> n){m_notes=std::move(n);m_stats={};m_last=-std::numeric_limits<double>::infinity();m_real=0;for(auto const&v:m_notes)if(!v.fake)++m_real;}
 const JudgementStats&Stats()const{return m_stats;}const std::vector<JudgementNote>&Notes()const{return m_notes;}
 JudgementGrade Hit(std::size_t i,double sec){if(i>=m_notes.size())return JudgementGrade::None;auto&n=m_notes[i];if(n.fake)return JudgementGrade::Fake;if(n.hit)return JudgementGrade::AlreadyHit;auto g=JudgeDelta(n.type,n.startSeconds,sec);if(g==JudgementGrade::None)return g;n.hit=true;n.hitSeconds=sec;if(n.type!=2)n.holdJudged=true;Recalculate(sec);return g;}
 JudgementGrade HitNearest(double sec,std::size_t*index=nullptr){std::size_t best=static_cast<std::size_t>(-1);double dist=std::numeric_limits<double>::max();for(std::size_t i=0;i<m_notes.size();++i){auto const&n=m_notes[i];if(n.fake||n.hit||n.missed)continue;double d=std::abs(n.startSeconds-sec);if(d<dist&&JudgeDelta(n.type,n.startSeconds,sec)!=JudgementGrade::None){best=i;dist=d;}}if(index)*index=best;return best==static_cast<std::size_t>(-1)?JudgementGrade::None:Hit(best,sec);}
 static double SegmentDistance(double px,double py,double ax,double ay,double bx,double by){double dx=bx-ax,dy=by-ay,len=dx*dx+dy*dy;double t=len>1e-9?std::clamp(((px-ax)*dx+(py-ay)*dy)/len,0.0,1.0):0;return std::hypot(px-(ax+t*dx),py-(ay+t*dy));}
 void PointerPress(double sec,double x,double y,bool fingerGlitched=false){if(fingerGlitched)return;for(std::size_t i=0;i<m_notes.size();++i){auto&n=m_notes[i];if(n.fake||n.hit||n.missed)continue;auto w=GetJudgementWindow(n.type);double d=n.startSeconds-sec;if(d>w.bad[1]||d<w.bad[0])continue;double distance=PointToLineDistance(n.x,n.y,n.direction,x,y);if(distance>n.judgeRadius)continue;if(n.type==1)Hit(i,sec);else if(n.type==2){if(Hit(i,sec)!=JudgementGrade::None)n.pointerHeld=true;}}}
 void PointerMove(double sec,bool down,bool fingerGlitched,double x,double y,double px,double py){if(!down||fingerGlitched)return;for(auto&n:m_notes){if(n.fake||n.hit||n.missed)continue;auto w=GetJudgementWindow(n.type);double d=n.startSeconds-sec;if(d>w.bad[1]||d<w.bad[0])continue;double distance=PointToLineDistance(n.x,n.y,n.direction,x,y);if(n.type==4&&distance<=n.judgeRadius){n.prejudged=true;n.pointerHeld=true;}else if(n.type==3&&SegmentCrossesLineWithinDistance(px,py,x,y,n.x,n.y,n.direction,n.judgeRadius)){n.prejudged=true;}}}
 void PointerRelease(double sec){for(auto&n:m_notes){if(n.type==2&&n.hit&&n.pointerHeld){n.pointerHeld=false;if(sec<n.endSeconds-.22){n.hit=false;n.missed=true;n.hitSeconds=std::numeric_limits<double>::quiet_NaN();}else n.holdJudged=true;}if(n.type==4)n.pointerHeld=false;}Recalculate(sec);}
 void Tick(double sec,bool autoplay=false){if(sec<m_last){for(auto&n:m_notes){if(std::isfinite(n.hitSeconds)&&sec<n.hitSeconds){n.hit=false;n.hitSeconds=std::numeric_limits<double>::quiet_NaN();n.holdJudged=false;n.pointerHeld=false;}if(sec<n.startSeconds)n.missed=false;if(sec<n.endSeconds-.22)n.holdJudged=false;}Recalculate(sec);}m_last=sec;
 for(auto&n:m_notes){if(n.fake||n.hit||n.missed)continue;if(autoplay&&sec>=n.startSeconds){n.hit=true;n.hitSeconds=n.startSeconds;if(n.type!=2||sec>=n.endSeconds-.22)n.holdJudged=true;continue;}auto w=GetJudgementWindow(n.type);if(sec>n.startSeconds+w.bad[1]){n.missed=true;continue;}if((n.type==3||n.type==4)&&n.prejudged&&sec>=n.startSeconds){n.hit=true;n.hitSeconds=sec;n.holdJudged=true;}}
 for(auto&n:m_notes)if(n.type==2&&n.hit&&!n.holdJudged&&sec>=n.endSeconds-.22)n.holdJudged=true;Recalculate(sec);}
 void ResetJudgements(){for(auto&n:m_notes){n.hit=n.missed=n.holdJudged=n.prejudged=n.pointerHeld=false;n.hitSeconds=std::numeric_limits<double>::quiet_NaN();}m_stats={};m_last=-std::numeric_limits<double>::infinity();}
};
}
