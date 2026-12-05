#pragma once
#include "Math.h"
#include "RpeModel.h"
#include "RpeSchema.h"
#include <functional>
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
namespace Ez::PhiEdit::Core
{
struct Polygon final{std::vector<Math::Point> points;};
inline Math::Point RotateAround(Math::Point p,Math::Point anchor,double degrees){
 const double r=degrees*Math::DegToRad,c=std::cos(r),s=std::sin(r),x=p.x-anchor.x,y=p.y-anchor.y;return {anchor.x+x*c-y*s,anchor.y+x*s+y*c};
inline double PolygonArea(Polygon const&p){double a=0;if(p.points.size()<3)return 0;for(std::size_t i=0;i<p.points.size();++i){auto x=p.points[i],y=p.points[(i+1)%p.points.size()];a+=x.x*y.y-y.x*x.y;}return std::abs(a)*.5;}
inline Polygon IntersectConvexPolygons(Polygon const&subject,Polygon const&clip){
 Polygon out=subject;if(subject.points.size()<3||clip.points.size()<3)return{};
 auto area=[](Polygon const&p){double a=0;for(std::size_t i=0;i<p.points.size();++i){auto x=p.points[i],y=p.points[(i+1)%p.points.size()];a+=x.x*y.y-y.x*x.y;}return a*.5;};
 const double sign=area(clip)>=0?1.0:-1.0;
 auto cross=[](Math::Point a,Math::Point b,Math::Point p){return(b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);};
 auto inside=[&](Math::Point a,Math::Point b,Math::Point p){return sign*cross(a,b,p)>=-1e-9;};
 auto intersect=[](Math::Point p,Math::Point q,Math::Point a,Math::Point b){double x1=p.x,y1=p.y,x2=q.x,y2=q.y,x3=a.x,y3=a.y,x4=b.x,y4=b.y;double d=(x1-x2)*(y3-y4)-(y1-y2)*(x3-x4);if(std::abs(d)<1e-12)return q;double c1=x1*y2-y1*x2,c2=x3*y4-y3*x4;return Math::Point{(c1*(x3-x4)-(x1-x2)*c2)/d,(c1*(y3-y4)-(y1-y2)*c2)/d};};
 for(std::size_t e=0;e<clip.points.size();++e){auto a=clip.points[e],b=clip.points[(e+1)%clip.points.size()];auto input=std::move(out);out.points.clear();if(input.points.empty())break;auto prev=input.points.back();bool pin=inside(a,b,prev);for(auto cur:input.points){bool cin=inside(a,b,cur);if(cin){if(!pin)out.points.push_back(intersect(prev,cur,a,b));out.points.push_back(cur);}else if(pin)out.points.push_back(intersect(prev,cur,a,b));prev=cur;pin=cin;}}
 return out;
}
inline bool IsBlockAreaActiveAt(winrt::Windows::Data::Json::JsonObject const&area,double seconds,std::function<double(winrt::Windows::Data::Json::JsonArray const&)> const&toSeconds){
 using namespace winrt::Windows::Data::Json;if(!RpeSchema::IsArray(area,L"activeIntervals"))return false;auto a=area.GetNamedArray(L"activeIntervals");
 for(std::uint32_t i=0;i<a.Size();++i){auto v=a.GetAt(i).GetObject();double s=toSeconds(v.GetNamedArray(L"startTime")),e=toSeconds(v.GetNamedArray(L"endTime"));if(seconds>=s&&seconds<=e)return true;}return false;
}
inline Polygon EvaluateBlockAreaAtTime(winrt::Windows::Data::Json::JsonObject const&area,double seconds,std::function<double(winrt::Windows::Data::Json::JsonArray const&)> const&toSeconds){
 using namespace winrt::Windows::Data::Json;auto bl=area.GetNamedObject(L"bottomLeft"),tr=area.GetNamedObject(L"topRight");
 Math::Point bottom{bl.GetNamedNumber(L"x"),bl.GetNamedNumber(L"y")},top{tr.GetNamedNumber(L"x"),tr.GetNamedNumber(L"y")};
 Math::Point base{(bottom.x+top.x)/2,(bottom.y+top.y)/2},center=base;
 auto anchorOf=[&](JsonObject const&e){if(RpeSchema::IsObject(e,L"anchor")){auto a=e.GetNamedObject(L"anchor");return Math::Point{a.GetNamedNumber(L"x"),a.GetNamedNumber(L"y")};}if(RpeSchema::IsArray(e,L"anchor")){auto a=e.GetNamedArray(L"anchor");if(a.Size()==2)return Math::Point{a.GetAt(0).GetNumber(),a.GetAt(1).GetNumber()};}return base;};
 auto sample=[&](wchar_t const*key,double fallback){if(!RpeSchema::IsArray(area,key))return fallback;auto events=area.GetNamedArray(key);double v=fallback;for(std::uint32_t i=0;i<events.Size();++i){auto e=events.GetAt(i).GetObject();if(RpeSchema::IsBool(e,L"isDisabled")&&e.GetNamedBoolean(L"isDisabled"))continue;double s=toSeconds(e.GetNamedArray(L"startTime")),t=toSeconds(e.GetNamedArray(L"endTime"));if(seconds<s)break;if(seconds>=t)v=e.GetNamedNumber(L"end");else return RpeSchema::SampleNumberEvent(e,t>s?(seconds-s)/(t-s):1,v);}return v;};
 auto accumulate=[&](wchar_t const*key,int kind){if(!RpeSchema::IsArray(area,key))return;auto events=area.GetNamedArray(key);for(std::uint32_t i=0;i<events.Size();++i){auto e=events.GetAt(i).GetObject();if(RpeSchema::IsBool(e,L"isDisabled")&&e.GetNamedBoolean(L"isDisabled"))continue;double s=toSeconds(e.GetNamedArray(L"startTime")),t=toSeconds(e.GetNamedArray(L"endTime"));if(seconds<s)break;double from=RpeSchema::IsNumber(e,L"transformStart")?e.GetNamedNumber(L"transformStart"):e.GetNamedNumber(L"start");double to=RpeSchema::IsNumber(e,L"transformEnd")?e.GetNamedNumber(L"transformEnd"):e.GetNamedNumber(L"end");double current=seconds>=t?to:RpeSchema::SampleNumberEvent(e,t>s?(seconds-s)/(t-s):1,from);auto anchor=anchorOf(e);if(kind==2){double r=(current-from)*Math::DegToRad,c=std::cos(r),sn=std::sin(r),dx=center.x-anchor.x,dy=center.y-anchor.y;center={anchor.x+dx*c+dy*sn,anchor.y-dx*sn+dy*c};}else{double ratio=std::abs(from)<1e-12?1:current/from;if(!std::isfinite(ratio))ratio=1;if(kind==0)center.x=anchor.x+(center.x-anchor.x)*ratio;else center.y=anchor.y+(center.y-anchor.y)*ratio;}if(seconds<t)break;}};
 accumulate(L"scaleXEvents",0);accumulate(L"scaleYEvents",1);accumulate(L"rotateEvents",2);
 center.x+=sample(L"moveXEvents",0);center.y+=sample(L"moveYEvents",0);
 Math::Point scale{sample(L"scaleXEvents",1),sample(L"scaleYEvents",1)};double rotation=sample(L"rotateEvents",0);
 Polygon p{{bottom,{top.x,bottom.y},top,{bottom.x,top.y}}};
 for(auto&v:p.points){v={base.x+(v.x-base.x)*scale.x,base.y+(v.y-base.y)*scale.y};v=RotateAround(v,base,rotation);v.x+=center.x-base.x;v.y+=center.y-base.y;}
 return p;
}
}

}
inline Polygon TransformBlockAreaRectangle(Math::Point bottomLeft,Math::Point topRight,Math::Point center,Math::Point scale,double rotation){
 Polygon p{{bottomLeft,{topRight.x,bottomLeft.y},topRight,{bottomLeft.x,topRight.y}}};
 for(auto& v:p.points){v={center.x+(v.x-center.x)*scale.x,center.y+(v.y-center.y)*scale.y};v=RotateAround(v,center,rotation);}return p;
}
inline bool PointInPolygon(const Polygon& polygon,Math::Point p){
 bool inside=false;const auto& v=polygon.points;if(v.size()<3)return false;
 for(std::size_t i=0,j=v.size()-1;i<v.size();j=i++){const auto&a=v[i];const auto&b=v[j];const bool cross=((a.y>p.y)!=(b.y>p.y))&&(p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x);if(cross)inside=!inside;}return inside;
}
inline bool PolygonsIntersect(const Polygon&a,const Polygon&b){
 auto orient=[](Math::Point p,Math::Point q,Math::Point r){return (q.x-p.x)*(r.y-p.y)-(q.y-p.y)*(r.x-p.x);};
 auto on=[](Math::Point p,Math::Point q,Math::Point r){return std::min(p.x,r.x)<=q.x&&q.x<=std::max(p.x,r.x)&&std::min(p.y,r.y)<=q.y&&q.y<=std::max(p.y,r.y);};
 for(std::size_t i=0;i<a.points.size();++i)for(std::size_t j=0;j<b.points.size();++j){auto p=a.points[i],q=a.points[(i+1)%a.points.size()],r=b.points[j],s=b.points[(j+1)%b.points.size()];double o1=orient(p,q,r),o2=orient(p,q,s),o3=orient(r,s,p),o4=orient(r,s,q);if(((o1>0&&o2<0)||(o1<0&&o2>0))&&((o3>0&&o4<0)||(o3<0&&o4>0)))return true;if(o1==0&&on(p,r,q)||o2==0&&on(p,s,q)||o3==0&&on(r,p,s)||o4==0&&on(r,q,s))return true;}
 return (!a.points.empty()&&PointInPolygon(b,a.points.front()))||(!b.points.empty()&&PointInPolygon(a,b.points.front()));
}
}
