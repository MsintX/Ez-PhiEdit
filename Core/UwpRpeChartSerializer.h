#pragma once
// Full typed RPE chart serializer for UWP JSON documents.
#include "RpeModel.h"
#include <winrt/Windows.Data.Json.h>
#include <string>
#include <vector>

namespace Ez::PhiEdit::Uwp
{
    class RpeChartSerializer final
    {
        using namespacePlaceholder=int;
        using JsonObject=winrt::Windows::Data::Json::JsonObject;
        using JsonArray=winrt::Windows::Data::Json::JsonArray;
        using JsonValue=winrt::Windows::Data::Json::JsonValue;
        static JsonValue Num(double v){return JsonValue::CreateNumberValue(v);}
        static JsonValue Str(std::string const&v){return JsonValue::CreateStringValue(winrt::to_hstring(v));}
        static JsonValue Bool(bool v){return JsonValue::CreateBooleanValue(v);}
        static JsonArray BeatsJson(Core::Beats const&input){
            auto b=Core::NormalizeBeats(input);JsonArray a;a.Append(Num(static_cast<double>(b.integer)));a.Append(Num(static_cast<double>(b.numerator)));a.Append(Num(static_cast<double>(b.denominator)));return a;
        }
        static JsonObject PointJson(Core::Point const&p){
            JsonObject o;o.Insert(L"x",Num(p[0]));o.Insert(L"y",Num(p[1]));return o;
        }
        static JsonArray ColorJson(Core::Color const&c){
            JsonArray a;for(auto v:c)a.Append(Num(v));return a;
        }
        template<class T,class WriteValue>
        static JsonObject EventJson(Core::Event<T> const&e,WriteValue writer){
            JsonObject o;o.Insert(L"bezier",Num(static_cast<int>(e.bezier)));
            JsonArray points;for(auto v:e.bezierPoints)points.Append(Num(v));o.Insert(L"bezierPoints",points);
            o.Insert(L"easingLeft",Num(e.easingLeft));o.Insert(L"easingRight",Num(e.easingRight));
            o.Insert(L"easingType",Num(static_cast<int>(e.easingType)));
            o.Insert(L"start",writer(e.start));o.Insert(L"end",writer(e.end));
            o.Insert(L"startTime",BeatsJson(e.startTime));o.Insert(L"endTime",BeatsJson(e.endTime));
            o.Insert(L"linkgroup",Num(e.linkgroup));o.Insert(L"isDisabled",Bool(e.isDisabled));
            if(e.anchor)o.Insert(L"anchor",PointJson(*e.anchor));
            if(e.transformStart)o.Insert(L"transformStart",Num(*e.transformStart));
            if(e.transformEnd)o.Insert(L"transformEnd",Num(*e.transformEnd));
            if(!e.id.empty())o.Insert(L"id",Str(e.id));
            if(e.judgeLineNumber)o.Insert(L"judgeLineNumber",Num(e.judgeLineNumber));
            if(e.eventNumber)o.Insert(L"eventNumber",Num(e.eventNumber));
            if(e.eventLayerId!="0")o.Insert(L"eventLayerId",Str(e.eventLayerId));
            if(!e.type.empty())o.Insert(L"type",Str(e.type));
            return o;
        }
        template<class T,class Writer>
        static JsonArray EventsJson(std::vector<Core::Event<T>> const&events,Writer writer){
            JsonArray a;for(auto const&e:events)a.Append(EventJson(e,writer));return a;
        }
        static JsonObject NoteJson(Core::Note const&n){
            JsonObject o;o.Insert(L"above",Num(static_cast<int>(n.above)));o.Insert(L"alpha",Num(n.alpha));
            o.Insert(L"startTime",BeatsJson(n.startTime));o.Insert(L"endTime",BeatsJson(n.endTime));
            o.Insert(L"type",Num(static_cast<int>(n.type)));o.Insert(L"isFake",Num(static_cast<int>(n.isFake)));
            o.Insert(L"positionX",Num(n.positionX));o.Insert(L"size",Num(n.size));o.Insert(L"speed",Num(n.speed));
            o.Insert(L"yOffset",Num(n.yOffset));o.Insert(L"visibleTime",Num(n.visibleTime));o.Insert(L"judgeArea",Num(n.judgeArea));
            if(n.tint)o.Insert(L"tint",ColorJson(*n.tint));if(n.tintHitEffects)o.Insert(L"tintHitEffects",ColorJson(*n.tintHitEffects));
            if(n.hitsound)o.Insert(L"hitsound",Str(*n.hitsound));if(!n.id.empty())o.Insert(L"id",Str(n.id));
            o.Insert(L"judgeLineNumber",Num(n.judgeLineNumber));o.Insert(L"noteNumber",Num(n.noteNumber));o.Insert(L"highlight",Bool(n.highlight));
            return o;
        }
        template<class T,class Writer>
        static JsonArray ControlsJson(std::vector<T> const&items,wchar_t const*key,Writer writer){
            JsonArray a;for(auto const&v:items){JsonObject o;o.Insert(L"easing",Num(static_cast<int>(v.easing)));o.Insert(key,Num(writer(v)));o.Insert(L"x",Num(v.x));a.Append(o);}return a;
        }
        static JsonObject LineJson(Core::JudgeLine const&line){
            JsonObject o;o.Insert(L"Group",Num(line.Group));o.Insert(L"Name",Str(line.Name));o.Insert(L"Texture",Str(line.Texture));
            o.Insert(L"father",Num(line.father));o.Insert(L"isCover",Num(static_cast<int>(line.isCover)));o.Insert(L"zOrder",Num(line.zOrder));
            o.Insert(L"bpmfactor",Num(line.bpmfactor));o.Insert(L"anchor",PointJson(line.anchor));o.Insert(L"rotateWithFather",Bool(line.rotateWithFather));
            if(line.attachUI)o.Insert(L"attachUI",Str(*line.attachUI));
            o.Insert(L"alphaControl",ControlsJson(line.alphaControl,L"alpha",[](auto const&v){return v.alpha;}));
            o.Insert(L"posControl",ControlsJson(line.posControl,L"pos",[](auto const&v){return v.pos;}));
            o.Insert(L"sizeControl",ControlsJson(line.sizeControl,L"size",[](auto const&v){return v.size;}));
            o.Insert(L"skewControl",ControlsJson(line.skewControl,L"skew",[](auto const&v){return v.skew;}));
            o.Insert(L"yControl",ControlsJson(line.yControl,L"y",[](auto const&v){return v.y;}));
            JsonArray layers;for(auto const&layer:line.eventLayers){
                JsonObject l;l.Insert(L"moveXEvents",EventsJson(layer.moveXEvents,[](double v){return Num(v);}));
                l.Insert(L"moveYEvents",EventsJson(layer.moveYEvents,[](double v){return Num(v);}));
                l.Insert(L"rotateEvents",EventsJson(layer.rotateEvents,[](double v){return Num(v);}));
                l.Insert(L"alphaEvents",EventsJson(layer.alphaEvents,[](double v){return Num(v);}));
                l.Insert(L"speedEvents",EventsJson(layer.speedEvents,[](double v){return Num(v);}));layers.Append(l);
            }o.Insert(L"eventLayers",layers);
            JsonObject ext;ext.Insert(L"scaleXEvents",EventsJson(line.extended.scaleXEvents,[](double v){return Num(v);}));
            ext.Insert(L"scaleYEvents",EventsJson(line.extended.scaleYEvents,[](double v){return Num(v);}));
            ext.Insert(L"colorEvents",EventsJson(line.extended.colorEvents,[](Core::Color const&v){return ColorJson(v);}));
            ext.Insert(L"paintEvents",EventsJson(line.extended.paintEvents,[](double v){return Num(v);}));
            ext.Insert(L"textEvents",EventsJson(line.extended.textEvents,[](std::string const&v){return Str(v);}));
            ext.Insert(L"inclineEvents",EventsJson(line.extended.inclineEvents,[](double v){return Num(v);}));o.Insert(L"extended",ext);
            JsonArray notes;for(auto const&note:line.notes)notes.Append(NoteJson(note));o.Insert(L"notes",notes);
            return o;
        }
        static JsonObject BlockAreaJson(Core::BlockArea const&a){
            JsonObject o;o.Insert(L"Name",Str(a.Name));o.Insert(L"appearTime",BeatsJson(a.appearTime));o.Insert(L"disappearTime",BeatsJson(a.disappearTime));
            o.Insert(L"bottomLeft",PointJson(a.bottomLeft));o.Insert(L"topRight",PointJson(a.topRight));o.Insert(L"editorPositionX",Num(a.editorPositionX));
            o.Insert(L"isInvert",Bool(a.isInvert));o.Insert(L"index",Num(a.index));
            JsonArray intervals;for(auto const&i:a.activeIntervals){JsonObject v;v.Insert(L"startTime",BeatsJson(i.startTime));v.Insert(L"endTime",BeatsJson(i.endTime));v.Insert(L"readyFlash",Num(i.readyFlash));intervals.Append(v);}o.Insert(L"activeIntervals",intervals);
            o.Insert(L"moveXEvents",EventsJson(a.moveXEvents,[](double v){return Num(v);}));
            o.Insert(L"moveYEvents",EventsJson(a.moveYEvents,[](double v){return Num(v);}));
            o.Insert(L"rotateEvents",EventsJson(a.rotateEvents,[](double v){return Num(v);}));
            o.Insert(L"scaleXEvents",EventsJson(a.scaleXEvents,[](double v){return Num(v);}));
            o.Insert(L"scaleYEvents",EventsJson(a.scaleYEvents,[](double v){return Num(v);}));
            return o;
        }
    public:
        static JsonObject Serialize(Core::Chart const&chart){
            JsonObject root,meta;meta.Insert(L"name",Str(chart.META.name));meta.Insert(L"charter",Str(chart.META.charter));
            meta.Insert(L"composer",Str(chart.META.composer));meta.Insert(L"illustration",Str(chart.META.illustration));
            meta.Insert(L"level",Str(chart.META.level));meta.Insert(L"offset",Num(chart.META.offset));
            meta.Insert(L"RPEVersion",Num(chart.META.RPEVersion));meta.Insert(L"is2573",Bool(chart.META.is2573));
            if(chart.META.song)meta.Insert(L"song",Str(*chart.META.song));if(chart.META.background)meta.Insert(L"background",Str(*chart.META.background));
            root.Insert(L"META",meta);
            JsonArray bpms;for(auto const&b:chart.BPMList){JsonObject o;o.Insert(L"bpm",Num(b.bpm));o.Insert(L"startTime",BeatsJson(b.startTime));bpms.Append(o);}root.Insert(L"BPMList",bpms);
            JsonArray groups;for(auto const&g:chart.judgeLineGroup)groups.Append(Str(g));root.Insert(L"judgeLineGroup",groups);
            JsonArray lines;for(auto const&line:chart.judgeLineList)lines.Append(LineJson(line));root.Insert(L"judgeLineList",lines);
            JsonArray areas;for(auto const&a:chart.blockAreaList)areas.Append(BlockAreaJson(a));root.Insert(L"blockAreaList",areas);
            return root;
        }
    };
}
