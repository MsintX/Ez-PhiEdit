#pragma once
// UWP JSON reader for the official Phigros chart format.
#include "OfficialModel.h"
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace Ez::PhiEdit::Uwp
{
    using namespace Ez::PhiEdit::Core;
    class OfficialChartParser final
    {
        using JsonObject=winrt::Windows::Data::Json::JsonObject;
        using JsonArray=winrt::Windows::Data::Json::JsonArray;
        using JsonValueType=winrt::Windows::Data::Json::JsonValueType;
        static double N(JsonObject const&o,wchar_t const*k,double d=0){
            return o&&o.HasKey(k)&&o.GetNamedValue(k).ValueType()==JsonValueType::Number?o.GetNamedNumber(k):d;
        }
        static bool B(JsonObject const&o,wchar_t const*k,bool d=false){
            return o&&o.HasKey(k)&&o.GetNamedValue(k).ValueType()==JsonValueType::Boolean?o.GetNamedBoolean(k):d;
        }
        static std::array<double,2> Pair(JsonObject const&o,wchar_t const*k,std::array<double,2>d={0,0}){
            if(!o||!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::Array)return d;
            auto a=o.GetNamedArray(k);if(a.Size()!=2||a.GetAt(0).ValueType()!=JsonValueType::Number||a.GetAt(1).ValueType()!=JsonValueType::Number)return d;
            return {a.GetAt(0).GetNumber(),a.GetAt(1).GetNumber()};
        }
        template<class T,class Parser>
        static std::vector<T> Array(JsonObject const&o,wchar_t const*k,Parser parser){
            std::vector<T> result;if(!o||!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::Array)return result;
            auto a=o.GetNamedArray(k);result.reserve(a.Size());
            for(std::uint32_t i=0;i<a.Size();++i)if(a.GetAt(i).ValueType()==JsonValueType::Object)result.push_back(parser(a.GetAt(i).GetObject()));
            return result;
        }
        static OfficialNote Note(JsonObject const&o){
            OfficialNote n;n.type=static_cast<std::int32_t>(N(o,L"type",1));n.time=N(o,L"time");
            n.holdTime=N(o,L"holdTime");n.positionX=N(o,L"positionX");n.speed=N(o,L"speed",1);n.floorPosition=N(o,L"floorPosition");return n;
        }
        static OfficialSpeedEvent Speed(JsonObject const&o){
            return {N(o,L"startTime"),N(o,L"endTime"),N(o,L"value"),N(o,L"floorPosition")};
        }
        static OfficialEvent Event(JsonObject const&o){
            return {N(o,L"startTime"),N(o,L"endTime"),N(o,L"start"),N(o,L"end"),N(o,L"start2"),N(o,L"end2")};
        }
        static OfficialJudgeLine JudgeLine(JsonObject const&o){
            OfficialJudgeLine l;l.bpm=N(o,L"bpm",120);
            l.notesAbove=Array<OfficialNote>(o,L"notesAbove",Note);l.notesBelow=Array<OfficialNote>(o,L"notesBelow",Note);
            l.speedEvents=Array<OfficialSpeedEvent>(o,L"speedEvents",Speed);
            l.judgeLineMoveEvents=Array<OfficialEvent>(o,L"judgeLineMoveEvents",Event);
            l.judgeLineRotateEvents=Array<OfficialEvent>(o,L"judgeLineRotateEvents",Event);
            l.judgeLineDisappearEvents=Array<OfficialEvent>(o,L"judgeLineDisappearEvents",Event);
            return l;
        }
        static OfficialBlockAreaMoveEvent Move(JsonObject const&o){
            OfficialBlockAreaMoveEvent e;e.endPosition=Pair(o,L"endPosition");e.time=N(o,L"time");
            e.easeTypeX=static_cast<std::int32_t>(N(o,L"easeTypeX"));e.easeTypeY=static_cast<std::int32_t>(N(o,L"easeTypeY"));return e;
        }
        static OfficialBlockAreaRotateEvent Rotate(JsonObject const&o){
            OfficialBlockAreaRotateEvent e;e.anchor=Pair(o,L"anchor");e.time=N(o,L"time");
            e.easeType=static_cast<std::int32_t>(N(o,L"easeType"));e.rotation=N(o,L"rotation");return e;
        }
        static OfficialBlockAreaScaleEvent Scale(JsonObject const&o){
            OfficialBlockAreaScaleEvent e;e.anchor=Pair(o,L"anchor");e.time=N(o,L"time");
            e.easeTypeX=static_cast<std::int32_t>(N(o,L"easeTypeX"));e.easeTypeY=static_cast<std::int32_t>(N(o,L"easeTypeY"));
            e.scale=Pair(o,L"scale",{1,1});return e;
        }
        static OfficialBlockArea BlockArea(JsonObject const&o){
            OfficialBlockArea a;a.topRightPercentage=Pair(o,L"topRightPercentage",{1,1});
            a.bottomLeftPercentage=Pair(o,L"bottomLeftPercentage",{0,0});
            a.appearTime=N(o,L"appearTime");a.enableTime=N(o,L"enableTime");
            a.disableTime=N(o,L"disableTime");a.disappearTime=N(o,L"disappearTime");
            a.isSubtract=B(o,L"isSubtract",false);
            a.moveEvents=Array<OfficialBlockAreaMoveEvent>(o,L"moveEvents",Move);
            a.rotateEvents=Array<OfficialBlockAreaRotateEvent>(o,L"rotateEvents",Rotate);
            a.scaleEvents=Array<OfficialBlockAreaScaleEvent>(o,L"scaleEvents",Scale);
            return a;
        }
    public:
        static Core::OfficialChart Parse(JsonObject const&root,std::vector<winrt::hstring>&errors){
            Core::OfficialChart chart;
            chart.formatVersion=static_cast<std::int32_t>(N(root,L"formatVersion",3));
            chart.offset=N(root,L"offset",0);
            chart.judgeLineList=Array<Core::OfficialJudgeLine>(root,L"judgeLineList",JudgeLine);
            chart.blockAreaList=Array<Core::OfficialBlockArea>(root,L"blockAreaList",BlockArea);
            if(chart.judgeLineList.empty())errors.push_back(L"官方谱面缺少 judgeLineList，转换结果将没有判定线。");
            if(chart.formatVersion!=1&&chart.formatVersion!=3)errors.push_back(L"官方谱面 formatVersion 不是 1 或 3，将按版本 3 的坐标格式转换。");
            for(std::size_t i=0;i<chart.judgeLineList.size();++i){
                if(chart.judgeLineList[i].bpm<=0){chart.judgeLineList[i].bpm=120;errors.push_back(L"判定线 "+winrt::to_hstring(i)+L" BPM 无效，已回退为 120。");}
            }
            return chart;
        }
    };
}
