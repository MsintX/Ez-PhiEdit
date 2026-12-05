#pragma once
#include "BlockAreaGeometry.h"
#include "RpeSchema.h"
#include "PolygonBoolean.h"
#include <functional>
#include <vector>
#include <winrt/Windows.Data.Json.h>

namespace Ez::PhiEdit::Core
{
    inline bool IsBlockAreaActiveAt(winrt::Windows::Data::Json::JsonObject const& area,
        double seconds, std::function<double(winrt::Windows::Data::Json::JsonArray const&)> const& toSeconds)
    {
        using namespace winrt::Windows::Data::Json;
        if(!RpeSchema::IsArray(area,L"activeIntervals"))return false;
        auto a=area.GetNamedArray(L"activeIntervals");
        for(std::uint32_t i=0;i<a.Size();++i) {
            auto v=a.GetAt(i).GetObject();
            if(seconds>=toSeconds(v.GetNamedArray(L"startTime"))&&seconds<=toSeconds(v.GetNamedArray(L"endTime")))return true;
        }
        return false;
    }

    inline Polygon EvaluateBlockAreaAtTime(winrt::Windows::Data::Json::JsonObject const& area,
        double seconds, std::function<double(winrt::Windows::Data::Json::JsonArray const&)> const& toSeconds)
    {
        using namespace winrt::Windows::Data::Json;
        auto bl=area.GetNamedObject(L"bottomLeft"),tr=area.GetNamedObject(L"topRight");
        Math::Point bottom{bl.GetNamedNumber(L"x"),bl.GetNamedNumber(L"y")};
        Math::Point top{tr.GetNamedNumber(L"x"),tr.GetNamedNumber(L"y")};
        Math::Point base{(bottom.x+top.x)/2,(bottom.y+top.y)/2};
        auto read=[&](wchar_t const* key) {
            std::vector<BlockAreaGeometryEvent> result;
            if(!RpeSchema::IsArray(area,key))return result;
            auto events=area.GetNamedArray(key);
            for(std::uint32_t i=0;i<events.Size();++i) {
                auto e=events.GetAt(i).GetObject();
                BlockAreaGeometryEvent v;
                v.cachedStartSeconds=toSeconds(e.GetNamedArray(L"startTime"));
                v.start=e.GetNamedNumber(L"start");v.end=e.GetNamedNumber(L"end");
                v.isDisabled=RpeSchema::IsBool(e,L"isDisabled")&&e.GetNamedBoolean(L"isDisabled");
                if(RpeSchema::IsObject(e,L"anchor")){auto a=e.GetNamedObject(L"anchor");v.anchor={a.GetNamedNumber(L"x"),a.GetNamedNumber(L"y")};v.hasAnchor=true;}
                else if(RpeSchema::IsArray(e,L"anchor")){auto a=e.GetNamedArray(L"anchor");if(a.Size()==2){v.anchor={a.GetAt(0).GetNumber(),a.GetAt(1).GetNumber()};v.hasAnchor=true;}}
                if(RpeSchema::IsNumber(e,L"transformStart"))v.transformStart=e.GetNamedNumber(L"transformStart");
                if(RpeSchema::IsNumber(e,L"transformEnd"))v.transformEnd=e.GetNamedNumber(L"transformEnd");
                const auto event=e;
                const auto convert=toSeconds;
                v.sampler=[event,convert](double now) {
                    double s=convert(event.GetNamedArray(L"startTime")),t=convert(event.GetNamedArray(L"endTime"));
                    if(now<=s)return event.GetNamedNumber(L"start");
                    if(now>=t)return event.GetNamedNumber(L"end");
                    return RpeSchema::SampleNumberEvent(event,t>s?(now-s)/(t-s):1.0,event.GetNamedNumber(L"start"));
                };
                result.push_back(std::move(v));
            }
            return result;
        };
        auto mx=read(L"moveXEvents"),my=read(L"moveYEvents"),rx=read(L"rotateEvents");
        auto sx=read(L"scaleXEvents"),sy=read(L"scaleYEvents");
        auto sample=[&](auto const& events,double fallback) {
            double value=fallback;
            for(auto const& e:events) {
                if(e.isDisabled||e.cachedStartSeconds>seconds)continue;
                value=e.sampler?e.sampler(seconds):e.end;
            }
            return value;
        };
        Math::Point position{base.x+sample(mx,0),base.y+sample(my,0)};
        Math::Point scale{sample(sx,1),sample(sy,1)};
        double rotation=sample(rx,0);
        auto corners=GetBlockAreaCorners(seconds,base,{(top.x-bottom.x)/2,(top.y-bottom.y)/2},
            position,rotation*Math::DegToRad,scale,sx,sy,rx);
        Polygon result;result.points.assign(corners.begin(),corners.end());return result;
    }
    inline std::vector<Polygon> EvaluateBlockAreaMaskAtTime(
        winrt::Windows::Data::Json::JsonArray const& areas,double seconds,
        std::function<double(winrt::Windows::Data::Json::JsonArray const&)> const& toSeconds,
        Polygon const& viewportBounds)
    {
        std::vector<Polygon> masks;
        for(std::uint32_t i=0;i<areas.Size();++i){
            auto area=areas.GetAt(i).GetObject();
            if(!IsBlockAreaActiveAt(area,seconds,toSeconds))continue;
            auto polygon=EvaluateBlockAreaAtTime(area,seconds,toSeconds);
            if(RpeSchema::IsBool(area,L"isInvert")&&area.GetNamedBoolean(L"isInvert")){
                auto inverse=PolygonBoolean::Difference({viewportBounds},{polygon});
                masks.insert(masks.end(),inverse.begin(),inverse.end());
            }else masks.push_back(std::move(polygon));
        }
        return PolygonBoolean::Union(masks);
    }

}
