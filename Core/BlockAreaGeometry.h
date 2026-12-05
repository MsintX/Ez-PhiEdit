#pragma once
#include "Math.h"
#include "RpeModel.h"
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>
namespace Ez::PhiEdit::Core
{
struct Polygon final{std::vector<Math::Point> points;};
inline Math::Point RotateAround(Math::Point p,Math::Point anchor,double degrees){
 const double r=degrees*Math::DegToRad,c=std::cos(r),s=std::sin(r),x=p.x-anchor.x,y=p.y-anchor.y;return {anchor.x+x*c-y*s,anchor.y+x*s+y*c};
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
