#pragma once
// Converts normalized RPE JSON into the typed runtime model used by renderer,
// judgement and editing operations.
#include "RpeSchema.h"
#include "RpeModel.h"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Ez::PhiEdit::Uwp
{
    class RpeModelParser final
    {
        using namespacePlaceholder = int;
        using JsonObject=winrt::Windows::Data::Json::JsonObject;
        using JsonArray=winrt::Windows::Data::Json::JsonArray;
        using JsonValue=winrt::Windows::Data::Json::JsonValue;
        using JsonValueType=winrt::Windows::Data::Json::JsonValueType;
        using namespace Core;

        static double Number(JsonObject const&o,wchar_t const*k,double fallback=0)
        {
            return o&&o.HasKey(k)&&o.GetNamedValue(k).ValueType()==JsonValueType::Number?o.GetNamedNumber(k):fallback;
        }
        static bool Boolean(JsonObject const&o,wchar_t const*k,bool fallback=false)
        {
            return o&&o.HasKey(k)&&o.GetNamedValue(k).ValueType()==JsonValueType::Boolean?o.GetNamedBoolean(k):fallback;
        }
        static std::string String(JsonObject const&o,wchar_t const*k,std::string fallback={})
        {
            if(!o||!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::String)return fallback;
            return winrt::to_string(o.GetNamedString(k));
        }
        static Beats Beat(JsonObject const&o,wchar_t const*k,Beats fallback=ZeroBeats)
        {
            if(!o||!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::Array)return fallback;
            auto a=o.GetNamedArray(k);if(a.Size()!=3)return fallback;
            for(std::uint32_t i=0;i<3;++i)if(a.GetAt(i).ValueType()!=JsonValueType::Number)return fallback;
            auto den=static_cast<std::int64_t>(a.GetAt(2).GetNumber());
            if(den==0)den=1;
            return NormalizeBeats({static_cast<std::int64_t>(a.GetAt(0).GetNumber()),static_cast<std::int64_t>(a.GetAt(1).GetNumber()),den});
        }
        static Point PointValue(JsonObject const&o,wchar_t const*k,Point fallback={0,0})
        {
            if(!o||!o.HasKey(k))return fallback;
            auto value=o.GetNamedValue(k);
            if(value.ValueType()==JsonValueType::Object){
                auto p=value.GetObject();return {Number(p,L"x",fallback[0]),Number(p,L"y",fallback[1])};
            }
            if(value.ValueType()==JsonValueType::Array){
                auto a=value.GetArray();if(a.Size()==2&&a.GetAt(0).ValueType()==JsonValueType::Number&&a.GetAt(1).ValueType()==JsonValueType::Number)
                    return {a.GetAt(0).GetNumber(),a.GetAt(1).GetNumber()};
            }
            return fallback;
        }
        static Color ColorValue(JsonObject const&o,wchar_t const*k,Color fallback={255,255,255})
        {
            if(!o||!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::Array)return fallback;
            auto a=o.GetNamedArray(k);if(a.Size()!=3)return fallback;
            Color c{};for(std::uint32_t i=0;i<3;++i){
                if(a.GetAt(i).ValueType()!=JsonValueType::Number)return fallback;
                c[i]=static_cast<std::uint8_t>(std::clamp(std::round(a.GetAt(i).GetNumber()),0.0,255.0));
            }return c;
        }
        static std::optional<Color> OptionalColor(JsonObject const&o,wchar_t const*k)
        {
            if(!o||!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::Array)return std::nullopt;
            return ColorValue(o,k);
        }
        static void ParseCommon(Event<double>&e,JsonObject const&o)
        {
            e.startTime=Beat(o,L"startTime");e.endTime=Beat(o,L"endTime",e.startTime);
            e.bezier=Number(o,L"bezier",0)==1?Bezier::On:Bezier::Off;
            if(o.HasKey(L"bezierPoints")&&o.GetNamedValue(L"bezierPoints").ValueType()==JsonValueType::Array){
                auto p=o.GetNamedArray(L"bezierPoints");if(p.Size()==4)for(std::uint32_t i=0;i<4;++i)e.bezierPoints[i]=p.GetAt(i).GetNumber();
            }
            e.easingLeft=Number(o,L"easingLeft",0);e.easingRight=Number(o,L"easingRight",1);
            e.easingType=static_cast<EasingType>(static_cast<int>(Number(o,L"easingType",1)));
            e.linkgroup=static_cast<std::int32_t>(Number(o,L"linkgroup",0));
            e.isDisabled=Boolean(o,L"isDisabled",false);e.id=String(o,L"id");
            e.judgeLineNumber=static_cast<std::int32_t>(Number(o,L"judgeLineNumber",0));
            e.eventNumber=static_cast<std::int32_t>(Number(o,L"eventNumber",0));
            e.eventLayerId=String(o,L"eventLayerId","0");e.type=String(o,L"type");
            if(o.HasKey(L"anchor"))e.anchor=PointValue(o,L"anchor");
            if(o.HasKey(L"transformStart"))e.transformStart=Number(o,L"transformStart");
            if(o.HasKey(L"transformEnd"))e.transformEnd=Number(o,L"transformEnd");
            if(o.HasKey(L"cachedSpeedQZH"))e.cachedSpeedQZH=Number(o,L"cachedSpeedQZH");
        }
        template<class T,class ReadValue>
        static Event<T> ParseEvent(JsonObject const&o,ReadValue readValue)
        {
            Event<T> event;
            // Common event metadata is type-independent.
            event.startTime=Beat(o,L"startTime");event.endTime=Beat(o,L"endTime",event.startTime);
            event.bezier=Number(o,L"bezier",0)==1?Bezier::On:Bezier::Off;
            if(o.HasKey(L"bezierPoints")&&o.GetNamedValue(L"bezierPoints").ValueType()==JsonValueType::Array){
                auto p=o.GetNamedArray(L"bezierPoints");if(p.Size()==4)for(std::uint32_t i=0;i<4;++i)event.bezierPoints[i]=p.GetAt(i).GetNumber();
            }
            event.easingLeft=Number(o,L"easingLeft",0);event.easingRight=Number(o,L"easingRight",1);
            event.easingType=static_cast<EasingType>(static_cast<int>(Number(o,L"easingType",1)));
            event.linkgroup=static_cast<std::int32_t>(Number(o,L"linkgroup",0));event.isDisabled=Boolean(o,L"isDisabled",false);
            event.id=String(o,L"id");event.judgeLineNumber=static_cast<std::int32_t>(Number(o,L"judgeLineNumber",0));
            event.eventNumber=static_cast<std::int32_t>(Number(o,L"eventNumber",0));event.eventLayerId=String(o,L"eventLayerId","0");event.type=String(o,L"type");
            if(o.HasKey(L"anchor"))event.anchor=PointValue(o,L"anchor");
            if(o.HasKey(L"transformStart"))event.transformStart=Number(o,L"transformStart");
            if(o.HasKey(L"transformEnd"))event.transformEnd=Number(o,L"transformEnd");
            if(o.HasKey(L"cachedSpeedQZH"))event.cachedSpeedQZH=Number(o,L"cachedSpeedQZH");
            event.start=readValue(o,L"start");event.end=readValue(o,L"end");
            return event;
        }
        template<class T,class Reader>
        static std::vector<Event<T>> Events(JsonObject const&o,wchar_t const*k,Reader reader)
        {
            std::vector<Event<T>> result;
            if(!o||!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::Array)return result;
            auto a=o.GetNamedArray(k);result.reserve(a.Size());
            for(std::uint32_t i=0;i<a.Size();++i)if(a.GetAt(i).ValueType()==JsonValueType::Object)result.push_back(ParseEvent<T>(a.GetAt(i).GetObject(),reader));
            return result;
        }
        static double ReadNumberValue(JsonObject const&o,wchar_t const*k){return Number(o,k,0);}
        static std::string ReadStringValue(JsonObject const&o,wchar_t const*k){return String(o,k);}
        static Color ReadColorValue(JsonObject const&o,wchar_t const*k){return ColorValue(o,k);}
        static Note ParseNote(JsonObject const&o)
        {
            Note n;n.startTime=Beat(o,L"startTime");n.endTime=Beat(o,L"endTime",n.startTime);
            n.above=static_cast<NoteAbove>(static_cast<int>(Number(o,L"above",1)));
            n.alpha=Number(o,L"alpha",255);n.type=static_cast<NoteType>(static_cast<int>(Number(o,L"type",1)));
            n.isFake=static_cast<NoteFake>(static_cast<int>(Number(o,L"isFake",0)));
            n.positionX=Number(o,L"positionX",0);n.size=Number(o,L"size",1);n.speed=Number(o,L"speed",1);
            n.yOffset=Number(o,L"yOffset",0);n.visibleTime=Number(o,L"visibleTime",999999);n.judgeArea=Number(o,L"judgeArea",1);
            n.tint=OptionalColor(o,L"tint");n.tintHitEffects=OptionalColor(o,L"tintHitEffects");
            if(o.HasKey(L"hitsound")&&o.GetNamedValue(L"hitsound").ValueType()==JsonValueType::String)n.hitsound=String(o,L"hitsound");
            n.id=String(o,L"id");n.judgeLineNumber=static_cast<std::int32_t>(Number(o,L"judgeLineNumber",0));
            n.noteNumber=static_cast<std::int32_t>(Number(o,L"noteNumber",0));n.highlight=Boolean(o,L"highlight",false);
            return n;
        }
        template<class T>
        static std::vector<T> ParseArray(JsonObject const&o,wchar_t const*k,auto parser)
        {
            std::vector<T> result;if(!o||!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::Array)return result;
            auto a=o.GetNamedArray(k);result.reserve(a.Size());
            for(std::uint32_t i=0;i<a.Size();++i)if(a.GetAt(i).ValueType()==JsonValueType::Object)result.push_back(parser(a.GetAt(i).GetObject()));
            return result;
        }
        static JudgeLine ParseLine(JsonObject const&o)
        {
            JudgeLine line;line.Group=static_cast<std::int32_t>(Number(o,L"Group",0));line.Name=String(o,L"Name","Untitled");
            line.Texture=String(o,L"Texture","line.png");line.father=static_cast<std::int32_t>(Number(o,L"father",-1));
            line.rotateWithFather=Boolean(o,L"rotateWithFather",false);line.isCover=static_cast<JudgeLineCover>(static_cast<int>(Number(o,L"isCover",1)));
            line.zOrder=static_cast<std::int32_t>(Number(o,L"zOrder",0));line.bpmfactor=Number(o,L"bpmfactor",1);
            line.anchor=PointValue(o,L"anchor",{0.5,0.5});
            if(o.HasKey(L"attachUI")&&o.GetNamedValue(L"attachUI").ValueType()==JsonValueType::String)line.attachUI=String(o,L"attachUI");
            auto controls=[&](wchar_t const*k,auto&out,wchar_t const*valueKey,double fallback){
                if(!o.HasKey(k)||o.GetNamedValue(k).ValueType()!=JsonValueType::Array)return;
                auto a=o.GetNamedArray(k);for(std::uint32_t i=0;i<a.Size();++i)if(a.GetAt(i).ValueType()==JsonValueType::Object){
                    auto v=a.GetAt(i).GetObject();using V=typename std::decay_t<decltype(out)>::value_type;
                    out.push_back(V{static_cast<EasingType>(static_cast<int>(Number(v,L"easing",1))),Number(v,valueKey,fallback),Number(v,L"x",0)});
                }
            };
            controls(L"alphaControl",line.alphaControl,L"alpha",1);controls(L"posControl",line.posControl,L"pos",1);
            controls(L"sizeControl",line.sizeControl,L"size",1);controls(L"skewControl",line.skewControl,L"skew",0);
            controls(L"yControl",line.yControl,L"y",1);

            if(o.HasKey(L"eventLayers")&&o.GetNamedValue(L"eventLayers").ValueType()==JsonValueType::Array){
                auto layers=o.GetNamedArray(L"eventLayers");
                for(std::uint32_t i=0;i<layers.Size();++i)if(layers.GetAt(i).ValueType()==JsonValueType::Object){
                    auto l=layers.GetAt(i).GetObject();EventLayer layer;
                    layer.moveXEvents=Events<double>(l,L"moveXEvents",ReadNumberValue);
                    layer.moveYEvents=Events<double>(l,L"moveYEvents",ReadNumberValue);
                    layer.rotateEvents=Events<double>(l,L"rotateEvents",ReadNumberValue);
                    layer.alphaEvents=Events<double>(l,L"alphaEvents",ReadNumberValue);
                    layer.speedEvents=Events<double>(l,L"speedEvents",ReadNumberValue);
                    line.eventLayers.push_back(std::move(layer));
                }
            }
            if(o.HasKey(L"extended")&&o.GetNamedValue(L"extended").ValueType()==JsonValueType::Object){
                auto x=o.GetNamedObject(L"extended");
                line.extended.scaleXEvents=Events<double>(x,L"scaleXEvents",ReadNumberValue);
                line.extended.scaleYEvents=Events<double>(x,L"scaleYEvents",ReadNumberValue);
                line.extended.colorEvents=Events<Color>(x,L"colorEvents",ReadColorValue);
                line.extended.paintEvents=Events<double>(x,L"paintEvents",ReadNumberValue);
                line.extended.textEvents=Events<std::string>(x,L"textEvents",ReadStringValue);
                line.extended.inclineEvents=Events<double>(x,L"inclineEvents",ReadNumberValue);
            }
            if(o.HasKey(L"notes")&&o.GetNamedValue(L"notes").ValueType()==JsonValueType::Array){
                auto notes=o.GetNamedArray(L"notes");for(std::uint32_t i=0;i<notes.Size();++i)if(notes.GetAt(i).ValueType()==JsonValueType::Object)line.notes.push_back(ParseNote(notes.GetAt(i).GetObject()));
            }
            return line;
        }
        static BlockArea ParseBlockArea(JsonObject const&o)
        {
            BlockArea a;a.Name=String(o,L"Name","噪域");a.appearTime=Beat(o,L"appearTime");a.disappearTime=Beat(o,L"disappearTime");
            a.bottomLeft=PointValue(o,L"bottomLeft");a.topRight=PointValue(o,L"topRight");
            a.editorPositionX=Number(o,L"editorPositionX",0);a.isInvert=Boolean(o,L"isInvert",false);a.index=static_cast<std::int32_t>(Number(o,L"index",0));
            a.activeIntervals=ParseArray<ActiveInterval>(o,L"activeIntervals",[](JsonObject const&v){ActiveInterval x;x.startTime=Beat(v,L"startTime");x.endTime=Beat(v,L"endTime",x.startTime);x.readyFlash=Number(v,L"readyFlash",0.5);return x;});
            a.moveXEvents=Events<double>(o,L"moveXEvents",ReadNumberValue);a.moveYEvents=Events<double>(o,L"moveYEvents",ReadNumberValue);
            a.rotateEvents=Events<double>(o,L"rotateEvents",ReadNumberValue);a.scaleXEvents=Events<double>(o,L"scaleXEvents",ReadNumberValue);a.scaleYEvents=Events<double>(o,L"scaleYEvents",ReadNumberValue);
            return a;
        }

    public:
        static Core::Chart Parse(JsonObject chart,std::vector<winrt::hstring>&errors)
        {
            Core::RpeSchema::Normalize(chart,errors);
            Core::Chart result;
            auto meta=chart.GetNamedObject(L"META");
            result.META.name=String(meta,L"name","unknown");result.META.charter=String(meta,L"charter","unknown");
            result.META.composer=String(meta,L"composer","unknown");result.META.illustration=String(meta,L"illustration","unknown");
            result.META.level=String(meta,L"level","SP Lv.?");result.META.offset=Number(meta,L"offset",0);
            result.META.RPEVersion=static_cast<std::int32_t>(Number(meta,L"RPEVersion",100));result.META.is2573=Boolean(meta,L"is2573",true);
            if(meta.HasKey(L"song")&&meta.GetNamedValue(L"song").ValueType()==JsonValueType::String)result.META.song=String(meta,L"song");
            if(meta.HasKey(L"background")&&meta.GetNamedValue(L"background").ValueType()==JsonValueType::String)result.META.background=String(meta,L"background");
            if(chart.HasKey(L"judgeLineGroup")){auto a=chart.GetNamedArray(L"judgeLineGroup");for(std::uint32_t i=0;i<a.Size();++i)if(a.GetAt(i).ValueType()==JsonValueType::String)result.judgeLineGroup.push_back(winrt::to_string(a.GetAt(i).GetString()));}
            auto bpms=chart.GetNamedArray(L"BPMList");for(std::uint32_t i=0;i<bpms.Size();++i){auto b=bpms.GetAt(i).GetObject();result.BPMList.push_back({Number(b,L"bpm",120),Beat(b,L"startTime")});}
            auto lines=chart.GetNamedArray(L"judgeLineList");for(std::uint32_t i=0;i<lines.Size();++i)if(lines.GetAt(i).ValueType()==JsonValueType::Object)result.judgeLineList.push_back(ParseLine(lines.GetAt(i).GetObject()));
            auto areas=chart.GetNamedArray(L"blockAreaList");for(std::uint32_t i=0;i<areas.Size();++i)if(areas.GetAt(i).ValueType()==JsonValueType::Object)result.blockAreaList.push_back(ParseBlockArea(areas.GetAt(i).GetObject()));
            result.CalculateSeconds();
            return result;
        }
    };
}
