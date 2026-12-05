#pragma once
// Ported from PhiEdit-2573 src/models/rpe/{chart,chartMeta,note,event,eventLayer,judgeLine,blockArea}.ts
// Copyright (c) 2025 程序小袁_2573. Licensed under the MIT License.
#include "Easing.h"
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Ez::PhiEdit::Core::RpeSchema
{
using namespace winrt::Windows::Data::Json;
inline bool Has(JsonObject const&o,wchar_t const*k){return o&&o.HasKey(k);}
inline JsonValueType Type(JsonObject const&o,wchar_t const*k){return Has(o,k)?o.GetNamedValue(k).ValueType():JsonValueType::Null;}
inline bool IsNumber(JsonObject const&o,wchar_t const*k){return Type(o,k)==JsonValueType::Number;}
inline bool IsString(JsonObject const&o,wchar_t const*k){return Type(o,k)==JsonValueType::String;}
inline bool IsBool(JsonObject const&o,wchar_t const*k){return Type(o,k)==JsonValueType::Boolean;}
inline bool IsArray(JsonObject const&o,wchar_t const*k){return Type(o,k)==JsonValueType::Array;}
inline bool IsObject(JsonObject const&o,wchar_t const*k){return Type(o,k)==JsonValueType::Object;}
inline JsonArray Time(double b){JsonArray a;a.Append(JsonValue::CreateNumberValue(std::floor(b)));a.Append(JsonValue::CreateNumberValue(0));a.Append(JsonValue::CreateNumberValue(1));return a;}
inline JsonArray Numbers(std::initializer_list<double> v){JsonArray a;for(auto n:v)a.Append(JsonValue::CreateNumberValue(n));return a;}
inline void Error(std::vector<winrt::hstring>&e,winrt::hstring const&c,wchar_t const*k,wchar_t const*t){e.push_back(c+L"."+k+L" 类型错误（应为"+t+L"），已使用默认值。");}
inline void Number(JsonObject&o,wchar_t const*k,double d,std::vector<winrt::hstring>&e,winrt::hstring const&c){if(!IsNumber(o,k)){if(Has(o,k))Error(e,c,k,L"数字");o.Insert(k,JsonValue::CreateNumberValue(d));}}
inline void String(JsonObject&o,wchar_t const*k,wchar_t const*d,std::vector<winrt::hstring>&e,winrt::hstring const&c){if(!IsString(o,k)){if(Has(o,k))Error(e,c,k,L"字符串");o.Insert(k,JsonValue::CreateStringValue(d));}}
inline void Boolean(JsonObject&o,wchar_t const*k,bool d,std::vector<winrt::hstring>&e,winrt::hstring const&c){if(!IsBool(o,k)){if(Has(o,k))Error(e,c,k,L"布尔值");o.Insert(k,JsonValue::CreateBooleanValue(d));}}
inline void Array(JsonObject&o,wchar_t const*k){if(!IsArray(o,k))o.Insert(k,JsonArray());}
inline void Object(JsonObject&o,wchar_t const*k){if(!IsObject(o,k))o.Insert(k,JsonObject());}
inline double BeatValue(JsonArray const&a){if(a.Size()!=3)return 0;auto d=a.GetAt(2).GetNumber();return a.GetAt(0).GetNumber()+a.GetAt(1).GetNumber()/(d==0?1:d);}
inline void BeatField(JsonObject&o,wchar_t const*k,double d,std::vector<winrt::hstring>&e,winrt::hstring const&c){
 if(!IsArray(o,k)||o.GetNamedArray(k).Size()!=3){if(Has(o,k))Error(e,c,k,L"三个数字组成的拍数数组");o.Insert(k,Time(d));return;}
 auto a=o.GetNamedArray(k);for(std::uint32_t i=0;i<3;++i)if(a.GetAt(i).ValueType()!=JsonValueType::Number){Error(e,c,k,L"三个数字组成的拍数数组");o.Insert(k,Time(d));return;}
 if(a.GetAt(2).GetNumber()==0){a.SetAt(2,JsonValue::CreateNumberValue(1));o.Insert(k,a);}
}
inline void ColorArray(JsonObject&o,wchar_t const*k){if(!IsArray(o,k)||o.GetNamedArray(k).Size()!=3){if(Has(o,k))o.Remove(k);return;}auto a=o.GetNamedArray(k);for(std::uint32_t i=0;i<3;++i)if(a.GetAt(i).ValueType()!=JsonValueType::Number){o.Remove(k);return;}}
inline void NormalizeEvent(JsonObject&ev,wchar_t const*kind,std::vector<winrt::hstring>&e,winrt::hstring const&c){
 Number(ev,L"bezier",0,e,c);if(ev.GetNamedNumber(L"bezier")!=0&&ev.GetNamedNumber(L"bezier")!=1){ev.Insert(L"bezier",JsonValue::CreateNumberValue(0));Error(e,c,L"bezier",L"0 或 1");}
 if(!IsArray(ev,L"bezierPoints")||ev.GetNamedArray(L"bezierPoints").Size()!=4)ev.Insert(L"bezierPoints",Numbers({0,0,1,1}));
 else {auto p=ev.GetNamedArray(L"bezierPoints");bool valid=true;for(std::uint32_t i=0;i<4;++i)valid=valid&&p.GetAt(i).ValueType()==JsonValueType::Number;if(!valid)ev.Insert(L"bezierPoints",Numbers({0,0,1,1}));}
 Number(ev,L"easingLeft",0,e,c);Number(ev,L"easingRight",1,e,c);Number(ev,L"easingType",1,e,c);Number(ev,L"linkgroup",0,e,c);
 if(ev.GetNamedNumber(L"easingType")<1||ev.GetNamedNumber(L"easingType")>29||std::floor(ev.GetNamedNumber(L"easingType"))!=ev.GetNamedNumber(L"easingType")){ev.Insert(L"easingType",JsonValue::CreateNumberValue(1));Error(e,c,L"easingType",L"1 到 29 的整数");}
 if(std::floor(ev.GetNamedNumber(L"linkgroup"))!=ev.GetNamedNumber(L"linkgroup")){ev.Insert(L"linkgroup",JsonValue::CreateNumberValue(0));Error(e,c,L"linkgroup",L"整数");}
 if(ev.GetNamedNumber(L"easingLeft")<0||ev.GetNamedNumber(L"easingRight")>1||ev.GetNamedNumber(L"easingLeft")>=ev.GetNamedNumber(L"easingRight")){ev.Insert(L"easingLeft",JsonValue::CreateNumberValue(0));ev.Insert(L"easingRight",JsonValue::CreateNumberValue(1));}
 BeatField(ev,L"startTime",0,e,c);BeatField(ev,L"endTime",BeatValue(ev.GetNamedArray(L"startTime")),e,c);Boolean(ev,L"isDisabled",false,e,c);
 if(std::wstring_view(kind)==L"color"){ColorArray(ev,L"start");ColorArray(ev,L"end");if(!IsArray(ev,L"start"))ev.Insert(L"start",Numbers({255,255,255}));if(!IsArray(ev,L"end"))ev.Insert(L"end",Numbers({255,255,255}));}
 else if(std::wstring_view(kind)==L"text"){String(ev,L"start",L"",e,c);String(ev,L"end",L"",e,c);}
 else {Number(ev,L"start",0,e,c);Number(ev,L"end",IsNumber(ev,L"start")?ev.GetNamedNumber(L"start"):0,e,c);}
 if(IsObject(ev,L"anchor")){auto a=ev.GetNamedObject(L"anchor");if(!IsNumber(a,L"x")||!IsNumber(a,L"y"))ev.Remove(L"anchor");}
 else if(IsArray(ev,L"anchor")){auto a=ev.GetNamedArray(L"anchor");if(a.Size()!=2||a.GetAt(0).ValueType()!=JsonValueType::Number||a.GetAt(1).ValueType()!=JsonValueType::Number)ev.Remove(L"anchor");}
}
inline void NormalizeEventArray(JsonObject&o,wchar_t const*k,wchar_t const*kind,std::vector<winrt::hstring>&e,winrt::hstring const&c){
 if(!IsArray(o,k)){if(Has(o,k))Error(e,c,k,L"数组");o.Insert(k,JsonArray());return;}auto a=o.GetNamedArray(k);
 for(std::uint32_t i=0;i<a.Size();++i){if(a.GetAt(i).ValueType()!=JsonValueType::Object){e.push_back(c+L"."+k+L"["+winrt::to_hstring(i)+L"] 不是对象，已替换为空事件。");a.SetAt(i,JsonObject());}auto v=a.GetAt(i).GetObject();NormalizeEvent(v,kind,e,c+L"."+k+L"["+winrt::to_hstring(i)+L"]");a.SetAt(i,v);}
 std::vector<JsonObject> sorted;for(std::uint32_t i=0;i<a.Size();++i)sorted.push_back(a.GetAt(i).GetObject());
 std::stable_sort(sorted.begin(),sorted.end(),[](auto const&x,auto const&y){return BeatValue(x.GetNamedArray(L"startTime"))<BeatValue(y.GetNamedArray(L"startTime"));});
 JsonArray out;for(auto const&v:sorted)out.Append(v);o.Insert(k,out);
}
inline void NormalizeNote(JsonObject&n,std::vector<winrt::hstring>&e,winrt::hstring const&c){
 BeatField(n,L"startTime",0,e,c);BeatField(n,L"endTime",BeatValue(n.GetNamedArray(L"startTime")),e,c);
 Number(n,L"positionX",0,e,c);Number(n,L"above",1,e,c);Number(n,L"alpha",255,e,c);Number(n,L"type",1,e,c);Number(n,L"isFake",0,e,c);
 Number(n,L"size",1,e,c);Number(n,L"speed",1,e,c);Number(n,L"yOffset",0,e,c);Number(n,L"visibleTime",999999,e,c);Number(n,L"judgeArea",1,e,c);
 auto bounded=[&](wchar_t const*k,double lo,double hi,double d){auto v=n.GetNamedNumber(k);if(v<lo||v>hi){n.Insert(k,JsonValue::CreateNumberValue(d));Error(e,c,k,L"合法范围内的数字");}};
 bounded(L"above",0,1,1);bounded(L"alpha",0,255,255);bounded(L"type",1,4,1);bounded(L"isFake",0,1,0);
 ColorArray(n,L"tint");ColorArray(n,L"color");ColorArray(n,L"tintHitEffects");if(Has(n,L"hitsound")&&!IsString(n,L"hitsound"))n.Remove(L"hitsound");
}
inline void NormalizeControls(JsonObject&line,wchar_t const*k,wchar_t const*valueKey,double value,std::vector<winrt::hstring>&e,winrt::hstring const&c){
 if(!IsArray(line,k)){JsonArray a;for(double x:{0.0,999999.0}){JsonObject v;v.Insert(L"x",JsonValue::CreateNumberValue(x));v.Insert(L"easing",JsonValue::CreateNumberValue(1));v.Insert(valueKey,JsonValue::CreateNumberValue(value));a.Append(v);}line.Insert(k,a);return;}
 auto a=line.GetNamedArray(k);for(std::uint32_t i=0;i<a.Size();++i){if(a.GetAt(i).ValueType()!=JsonValueType::Object)a.SetAt(i,JsonObject());auto v=a.GetAt(i).GetObject();Number(v,L"x",0,e,c);Number(v,L"easing",1,e,c);Number(v,valueKey,value,e,c);a.SetAt(i,v);}line.Insert(k,a);
}
inline void NormalizeLine(JsonObject&line,std::uint32_t index,std::vector<winrt::hstring>&e){
 auto c=L"judgeLineList["+winrt::to_hstring(index)+L"]";Number(line,L"Group",0,e,c);String(line,L"Name",L"Untitled",e,c);String(line,L"Texture",L"line.png",e,c);
 Number(line,L"father",-1,e,c);Number(line,L"isCover",1,e,c);Number(line,L"zOrder",index,e,c);Number(line,L"bpmfactor",1,e,c);Boolean(line,L"rotateWithFather",false,e,c);
 if(!IsArray(line,L"anchor")||line.GetNamedArray(L"anchor").Size()!=2)line.Insert(L"anchor",Numbers({.5,.5}));
 NormalizeControls(line,L"alphaControl",L"alpha",1,e,c);NormalizeControls(line,L"posControl",L"pos",1,e,c);NormalizeControls(line,L"sizeControl",L"size",1,e,c);NormalizeControls(line,L"skewControl",L"skew",0,e,c);NormalizeControls(line,L"yControl",L"y",1,e,c);
 Array(line,L"notes");auto notes=line.GetNamedArray(L"notes");for(std::uint32_t i=0;i<notes.Size();++i){if(notes.GetAt(i).ValueType()!=JsonValueType::Object)notes.SetAt(i,JsonObject());auto n=notes.GetAt(i).GetObject();NormalizeNote(n,e,c+L".notes["+winrt::to_hstring(i)+L"]");notes.SetAt(i,n);}
 std::vector<JsonObject> sorted;for(std::uint32_t i=0;i<notes.Size();++i)sorted.push_back(notes.GetAt(i).GetObject());std::stable_sort(sorted.begin(),sorted.end(),[](auto const&a,auto const&b){return BeatValue(a.GetNamedArray(L"startTime"))<BeatValue(b.GetNamedArray(L"startTime"));});JsonArray noteOut;for(auto const&n:sorted)noteOut.Append(n);line.Insert(L"notes",noteOut);line.Insert(L"numOfNotes",JsonValue::CreateNumberValue(noteOut.Size()));
 Array(line,L"eventLayers");auto layers=line.GetNamedArray(L"eventLayers");if(layers.Size()==0){
  auto makeConstant=[&](double value){JsonObject ev;ev.Insert(L"startTime",Time(0));ev.Insert(L"endTime",Time(1));ev.Insert(L"start",JsonValue::CreateNumberValue(value));ev.Insert(L"end",JsonValue::CreateNumberValue(value));NormalizeEvent(ev,L"number",e,c);JsonArray a;a.Append(ev);return a;};
  JsonObject l;l.Insert(L"moveXEvents",makeConstant(0));l.Insert(L"moveYEvents",makeConstant(0));l.Insert(L"rotateEvents",makeConstant(0));l.Insert(L"alphaEvents",makeConstant(255));l.Insert(L"speedEvents",makeConstant(10));layers.Append(l);
 }
 if(layers.Size()>4)e.push_back(c+L" 超过上游最多 4 个事件层的限制。");
 for(std::uint32_t i=0;i<layers.Size();++i){if(layers.GetAt(i).ValueType()!=JsonValueType::Object)layers.SetAt(i,JsonObject());auto l=layers.GetAt(i).GetObject();for(auto k:{L"moveXEvents",L"moveYEvents",L"rotateEvents",L"alphaEvents",L"speedEvents"})NormalizeEventArray(l,k,L"number",e,c+L".eventLayers["+winrt::to_hstring(i)+L"]");layers.SetAt(i,l);}line.Insert(L"eventLayers",layers);
 Object(line,L"extended");auto ext=line.GetNamedObject(L"extended");NormalizeEventArray(ext,L"scaleXEvents",L"number",e,c+L".extended");NormalizeEventArray(ext,L"scaleYEvents",L"number",e,c+L".extended");
 NormalizeEventArray(ext,L"colorEvents",L"color",e,c+L".extended");NormalizeEventArray(ext,L"paintEvents",L"number",e,c+L".extended");NormalizeEventArray(ext,L"textEvents",L"text",e,c+L".extended");NormalizeEventArray(ext,L"inclineEvents",L"number",e,c+L".extended");line.Insert(L"extended",ext);
 if(Has(line,L"attachUI")&&!IsString(line,L"attachUI"))line.Remove(L"attachUI");
}
inline void NormalizeBlockArea(JsonObject&a,std::uint32_t i,std::vector<winrt::hstring>&e){
 auto c=L"blockAreaList["+winrt::to_hstring(i)+L"]";String(a,L"Name",L"噪域",e,c);BeatField(a,L"appearTime",0,e,c);BeatField(a,L"disappearTime",0,e,c);Number(a,L"editorPositionX",0,e,c);Boolean(a,L"isInvert",false,e,c);
 for(auto k:{L"bottomLeft",L"topRight"}){if(!IsObject(a,k)){JsonObject p;p.Insert(L"x",JsonValue::CreateNumberValue(0));p.Insert(L"y",JsonValue::CreateNumberValue(0));a.Insert(k,p);}auto p=a.GetNamedObject(k);Number(p,L"x",0,e,c);Number(p,L"y",0,e,c);a.Insert(k,p);}
 Array(a,L"activeIntervals");auto intervals=a.GetNamedArray(L"activeIntervals");for(std::uint32_t j=0;j<intervals.Size();++j){if(intervals.GetAt(j).ValueType()!=JsonValueType::Object)intervals.SetAt(j,JsonObject());auto v=intervals.GetAt(j).GetObject();BeatField(v,L"startTime",0,e,c);BeatField(v,L"endTime",BeatValue(v.GetNamedArray(L"startTime")),e,c);Number(v,L"readyFlash",.5,e,c);intervals.SetAt(j,v);}a.Insert(L"activeIntervals",intervals);
 for(auto k:{L"moveXEvents",L"moveYEvents",L"rotateEvents",L"scaleXEvents",L"scaleYEvents"})NormalizeEventArray(a,k,L"number",e,c);
}
inline void Normalize(JsonObject&chart,std::vector<winrt::hstring>&errors){
 if(!IsObject(chart,L"META")){chart.Insert(L"META",JsonObject());errors.push_back(L"chart.META 缺失，已创建默认元数据。");}
 auto meta=chart.GetNamedObject(L"META");String(meta,L"name",L"unknown",errors,L"META");String(meta,L"charter",L"unknown",errors,L"META");String(meta,L"composer",L"unknown",errors,L"META");
 String(meta,L"illustration",L"unknown",errors,L"META");String(meta,L"level",L"SP Lv.?",errors,L"META");Number(meta,L"offset",0,errors,L"META");Number(meta,L"RPEVersion",100,errors,L"META");if(!IsBool(meta,L"is2573"))meta.Insert(L"is2573",JsonValue::CreateBooleanValue(true));chart.Insert(L"META",meta);
 Array(chart,L"judgeLineGroup");Array(chart,L"BPMList");auto bpms=chart.GetNamedArray(L"BPMList");if(bpms.Size()==0){JsonObject b;b.Insert(L"bpm",JsonValue::CreateNumberValue(120));b.Insert(L"startTime",Time(0));bpms.Append(b);errors.push_back(L"BPMList 为空，已添加 120 BPM。");}
 for(std::uint32_t i=0;i<bpms.Size();++i){if(bpms.GetAt(i).ValueType()!=JsonValueType::Object)bpms.SetAt(i,JsonObject());auto b=bpms.GetAt(i).GetObject();Number(b,L"bpm",120,errors,L"BPMList");BeatField(b,L"startTime",0,errors,L"BPMList");if(b.GetNamedNumber(L"bpm")<=0)b.Insert(L"bpm",JsonValue::CreateNumberValue(120));bpms.SetAt(i,b);}
 std::vector<JsonObject> bpmSorted;for(std::uint32_t i=0;i<bpms.Size();++i)bpmSorted.push_back(bpms.GetAt(i).GetObject());std::stable_sort(bpmSorted.begin(),bpmSorted.end(),[](auto const&a,auto const&b){return BeatValue(a.GetNamedArray(L"startTime"))<BeatValue(b.GetNamedArray(L"startTime"));});JsonArray bpmOut;for(auto const&b:bpmSorted)bpmOut.Append(b);chart.Insert(L"BPMList",bpmOut);
 Array(chart,L"judgeLineList");auto lines=chart.GetNamedArray(L"judgeLineList");if(lines.Size()==0){JsonObject l;l.Insert(L"notes",JsonArray());l.Insert(L"eventLayers",JsonArray());lines.Append(l);errors.push_back(L"judgeLineList 为空，已创建默认判定线。");}
 for(std::uint32_t i=0;i<lines.Size();++i){if(lines.GetAt(i).ValueType()!=JsonValueType::Object)lines.SetAt(i,JsonObject());auto l=lines.GetAt(i).GetObject();NormalizeLine(l,i,errors);lines.SetAt(i,l);}
 for(std::uint32_t i=0;i<lines.Size();++i){auto l=lines.GetAt(i).GetObject();int father=static_cast<int>(l.GetNamedNumber(L"father"));if(father>=static_cast<int>(lines.Size())||father==static_cast<int>(i)){l.Insert(L"father",JsonValue::CreateNumberValue(-1));errors.push_back(L"判定线父线索引无效，已解除父子绑定。");lines.SetAt(i,l);continue;}
  std::vector<bool> seen(lines.Size(),false);int current=father;bool cycle=false;while(current>=0&&current<static_cast<int>(lines.Size())){if(seen[static_cast<std::size_t>(current)]){cycle=true;break;}seen[static_cast<std::size_t>(current)]=true;auto parent=lines.GetAt(static_cast<std::uint32_t>(current)).GetObject();current=static_cast<int>(parent.GetNamedNumber(L"father"));}if(cycle){l.Insert(L"father",JsonValue::CreateNumberValue(-1));errors.push_back(L"判定线父子关系存在循环，已解除该判定线的父线绑定。");lines.SetAt(i,l);}}
 chart.Insert(L"judgeLineList",lines);
 Array(chart,L"blockAreaList");auto areas=chart.GetNamedArray(L"blockAreaList");for(std::uint32_t i=0;i<areas.Size();++i){if(areas.GetAt(i).ValueType()!=JsonValueType::Object)areas.SetAt(i,JsonObject());auto a=areas.GetAt(i).GetObject();NormalizeBlockArea(a,i,errors);areas.SetAt(i,a);}chart.Insert(L"blockAreaList",areas);
}
inline double SampleProgress(JsonObject const&ev,double t){
 t=std::clamp(t,0.0,1.0);if(IsNumber(ev,L"bezier")&&ev.GetNamedNumber(L"bezier")==1&&IsArray(ev,L"bezierPoints")){auto p=ev.GetNamedArray(L"bezierPoints");if(p.Size()==4){double lo=0,hi=1,u=.5;for(int i=0;i<24;++i){u=(lo+hi)*.5;double q=1-u;double x=3*q*q*u*p.GetAt(0).GetNumber()+3*q*u*u*p.GetAt(2).GetNumber()+u*u*u;if(x<t)lo=u;else hi=u;}double q=1-u;return 3*q*q*u*p.GetAt(1).GetNumber()+3*q*u*u*p.GetAt(3).GetNumber()+u*u*u;}}
 const double left=IsNumber(ev,L"easingLeft")?ev.GetNamedNumber(L"easingLeft"):0,right=IsNumber(ev,L"easingRight")?ev.GetNamedNumber(L"easingRight"):1;
 const auto type=static_cast<EasingType>(IsNumber(ev,L"easingType")?static_cast<int>(ev.GetNamedNumber(L"easingType")):1);
 const double a=EvaluateEasing(type,left),b=EvaluateEasing(type,right);if(std::abs(b-a)<1e-12)return t;return (EvaluateEasing(type,left+t*(right-left))-a)/(b-a);
}
inline double SampleNumberEvent(JsonObject const&ev,double t,double fallback=0){if(!IsNumber(ev,L"start")||!IsNumber(ev,L"end"))return fallback;return ev.GetNamedNumber(L"start")+(ev.GetNamedNumber(L"end")-ev.GetNamedNumber(L"start"))*SampleProgress(ev,t);}
}
