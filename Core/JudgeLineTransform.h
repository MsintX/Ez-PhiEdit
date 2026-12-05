#pragma once
#include "RpeSchema.h"
#include <algorithm>
#include <cmath>
#include <vector>
namespace Ez::PhiEdit::Core {
struct LinePose final{double x{0},y{0},rotation{0},alpha{1},scaleX{1},scaleY{1},floorPosition{0};};
class JudgeLineTransform final{
 using JsonObject=winrt::Windows::Data::Json::JsonObject;using JsonArray=winrt::Windows::Data::Json::JsonArray;
 JsonArray m_bpm{nullptr};
 double BeatSeconds(double beat)const{double seconds=0;if(m_bpm.Size()==0)return beat*.5;for(std::uint32_t i=0;i<m_bpm.Size();++i){auto b=m_bpm.GetAt(i).GetObject();double start=RpeSchema::BeatValue(b.GetNamedArray(L"startTime"));double next=i+1<m_bpm.Size()?RpeSchema::BeatValue(m_bpm.GetAt(i+1).GetObject().GetNamedArray(L"startTime")):beat;if(beat<=start)break;double until=std::min(beat,next);seconds+=(until-start)*60.0/b.GetNamedNumber(L"bpm");if(beat<=next)break;}return seconds;}
 double Sample(JsonObject const&o,wchar_t const*k,double sec,double fallback)const{if(!RpeSchema::IsArray(o,k))return fallback;auto a=o.GetNamedArray(k);double value=fallback;for(std::uint32_t i=0;i<a.Size();++i){auto e=a.GetAt(i).GetObject();if(RpeSchema::IsBool(e,L"isDisabled")&&e.GetNamedBoolean(L"isDisabled"))continue;double s=BeatSeconds(RpeSchema::BeatValue(e.GetNamedArray(L"startTime"))),t=BeatSeconds(RpeSchema::BeatValue(e.GetNamedArray(L"endTime")));if(sec<s)break;if(sec>=t)value=e.GetNamedNumber(L"end");else return RpeSchema::SampleNumberEvent(e,t>s?(sec-s)/(t-s):1,value);}return value;}
 LinePose Eval(JsonArray const&lines,std::uint32_t i,double sec,std::vector<bool>&visiting)const{
  if(i>=lines.Size()||visiting[i])return{};visiting[i]=true;auto line=lines.GetAt(i).GetObject();LinePose p{};
  if(RpeSchema::IsArray(line,L"eventLayers")){auto layers=line.GetNamedArray(L"eventLayers");for(std::uint32_t n=0;n<layers.Size();++n){auto l=layers.GetAt(n).GetObject();p.x+=Sample(l,L"moveXEvents",sec,0);p.y+=Sample(l,L"moveYEvents",sec,0);p.rotation+=Sample(l,L"rotateEvents",sec,0);p.alpha*=Sample(l,L"alphaEvents",sec,255)/255.0;}}
  if(RpeSchema::IsObject(line,L"extended")){auto x=line.GetNamedObject(L"extended");p.scaleX=Sample(x,L"scaleXEvents",sec,1);p.scaleY=Sample(x,L"scaleYEvents",sec,1);}
  int father=RpeSchema::IsNumber(line,L"father")?static_cast<int>(line.GetNamedNumber(L"father")):-1;
  if(father>=0&&father!=static_cast<int>(i)&&father<static_cast<int>(lines.Size())){auto f=Eval(lines,static_cast<std::uint32_t>(father),sec,visiting);double r=f.rotation*3.14159265358979323846/180,c=std::cos(r),s=std::sin(r),x=p.x,y=p.y;p.x=f.x+x*c-y*s;p.y=f.y+x*s+y*c;p.alpha*=f.alpha;if(RpeSchema::IsBool(line,L"rotateWithFather")&&line.GetNamedBoolean(L"rotateWithFather"))p.rotation+=f.rotation;}
  visiting[i]=false;return p;
 }
public:void SetBpm(JsonArray const&b){m_bpm=b;}double SecondsAtBeat(double b)const{return BeatSeconds(b);}
 double FloorPosition(JsonObject const&line,double sec)const{
  if(!RpeSchema::IsArray(line,L"eventLayers")||sec<=0)return 0;
  auto layers=line.GetNamedArray(L"eventLayers");double total=0;
  for(std::uint32_t li=0;li<layers.Size();++li){auto layer=layers.GetAt(li).GetObject();constexpr int steps=64;double dt=sec/steps,sum=0;
   for(int i=0;i<=steps;++i){double t=i*dt;double v=Sample(layer,L"speedEvents",t,0);sum+=(i==0||i==steps?1:(i%2?4:2))*v;}
   total+=sum*dt/3.0*120.0;
  }return total;
 }
 LinePose Evaluate(JsonArray const&lines,std::uint32_t i,double sec)const{std::vector<bool> v(lines.Size(),false);auto pose=Eval(lines,i,sec,v);if(i<lines.Size())pose.floorPosition=FloorPosition(lines.GetAt(i).GetObject(),sec);return pose;}
};
}
