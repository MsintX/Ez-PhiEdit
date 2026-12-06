#pragma once

// UWP JSON document adapter. Keeps unknown RPE properties intact by editing
// the original JsonObject rather than rebuilding the document from a partial model.
#include "Beats.h"
#include "RpeSchema.h"
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <limits>

namespace Ez::PhiEdit::Uwp
{
    using namespace winrt::Windows::Data::Json;
    using Ez::PhiEdit::Core::Beats;
    using Ez::PhiEdit::Core::BPM;

    struct ChartDocument final
    {
        JsonObject root{ nullptr };

        std::vector<winrt::hstring> recoveryMessages;
        std::vector<winrt::hstring> validationMessages;

        void RepairDefaults()
        {
            if (!root.HasKey(L"META") || root.GetNamedValue(L"META").ValueType()!=JsonValueType::Object) {
                JsonObject meta;
                meta.Insert(L"name",JsonValue::CreateStringValue(L"unknown"));
                meta.Insert(L"charter",JsonValue::CreateStringValue(L"unknown"));
                meta.Insert(L"composer",JsonValue::CreateStringValue(L"unknown"));
                meta.Insert(L"illustration",JsonValue::CreateStringValue(L"unknown"));
                meta.Insert(L"level",JsonValue::CreateStringValue(L"SP Lv.?"));
                meta.Insert(L"offset",JsonValue::CreateNumberValue(0));
                meta.Insert(L"RPEVersion",JsonValue::CreateNumberValue(100));
                meta.Insert(L"is2573",JsonValue::CreateBooleanValue(true));
                root.Insert(L"META",meta);
                recoveryMessages.push_back(L"META 缺失或类型错误，已创建默认元数据。");
            }
            if (!root.HasKey(L"BPMList") || root.GetNamedValue(L"BPMList").ValueType()!=JsonValueType::Array || root.GetNamedArray(L"BPMList").Size()==0) {
                JsonObject bpm; bpm.Insert(L"bpm",JsonValue::CreateNumberValue(120));
                bpm.Insert(L"startTime",MakeTime(0));
                JsonArray bpms; bpms.Append(bpm); root.Insert(L"BPMList",bpms);
                recoveryMessages.push_back(L"BPMList 缺失或类型错误，已创建 120 BPM 默认节点。");
            }
            if (!root.HasKey(L"judgeLineGroup") || root.GetNamedValue(L"judgeLineGroup").ValueType()!=JsonValueType::Array)
                root.Insert(L"judgeLineGroup",JsonArray());
            auto meta=root.GetNamedObject(L"META");
            auto metaString=[&](wchar_t const* key){if(!meta.HasKey(key))meta.Insert(key,JsonValue::CreateStringValue(L"unknown"));};
            metaString(L"name");metaString(L"charter");metaString(L"composer");metaString(L"illustration");metaString(L"level");
            if(!meta.HasKey(L"offset"))meta.Insert(L"offset",JsonValue::CreateNumberValue(0));
            if(!meta.HasKey(L"RPEVersion"))meta.Insert(L"RPEVersion",JsonValue::CreateNumberValue(100));
            if(!meta.HasKey(L"is2573"))meta.Insert(L"is2573",JsonValue::CreateBooleanValue(true));
            root.Insert(L"META",meta);
            if (!root.HasKey(L"blockAreaList") || root.GetNamedValue(L"blockAreaList").ValueType()!=JsonValueType::Array)
                root.Insert(L"blockAreaList",JsonArray());
            if (!root.HasKey(L"judgeLineList") || root.GetNamedValue(L"judgeLineList").ValueType()!=JsonValueType::Array ||
                root.GetNamedArray(L"judgeLineList").Size()==0) {
                root.Insert(L"judgeLineList",JsonArray());
                AddJudgeLine();
                recoveryMessages.push_back(L"judgeLineList 缺失或为空，已创建默认判定线。");
            }
            auto lines=Lines();
            for(std::uint32_t i=0;i<lines.Size();++i) {
                auto line=lines.GetAt(i).GetObject();
                auto ensureNumber=[&](wchar_t const* key,double value){if(!line.HasKey(key))line.Insert(key,JsonValue::CreateNumberValue(value));};
                ensureNumber(L"Group",0);ensureNumber(L"father",-1);ensureNumber(L"isCover",1);
                ensureNumber(L"zOrder",i);ensureNumber(L"bpmfactor",1);
                if(!line.HasKey(L"Name"))line.Insert(L"Name",JsonValue::CreateStringValue(L"Untitled"));
                if(!line.HasKey(L"Texture"))line.Insert(L"Texture",JsonValue::CreateStringValue(L"line.png"));
                if(!line.HasKey(L"anchor")){JsonArray a;a.Append(JsonValue::CreateNumberValue(.5));a.Append(JsonValue::CreateNumberValue(.5));line.Insert(L"anchor",a);}
                if(!line.HasKey(L"rotateWithFather"))line.Insert(L"rotateWithFather",JsonValue::CreateBooleanValue(false));
                if(!line.HasKey(L"notes")||line.GetNamedValue(L"notes").ValueType()!=JsonValueType::Array)line.Insert(L"notes",JsonArray());
                auto noteArray=line.GetNamedArray(L"notes");
                for(std::uint32_t ni=0;ni<noteArray.Size();++ni){
                    auto note=noteArray.GetAt(ni).GetObject();
                    auto numberDefault=[&](wchar_t const* key,double value){if(!note.HasKey(key))note.Insert(key,JsonValue::CreateNumberValue(value));};
                    numberDefault(L"above",1);numberDefault(L"alpha",255);numberDefault(L"type",1);numberDefault(L"isFake",0);
                    numberDefault(L"positionX",0);numberDefault(L"size",1);numberDefault(L"speed",1);numberDefault(L"yOffset",0);
                    numberDefault(L"visibleTime",999999);numberDefault(L"judgeArea",1);
                    if(!note.HasKey(L"startTime")||note.GetNamedValue(L"startTime").ValueType()!=JsonValueType::Array)note.Insert(L"startTime",MakeTime(0));
                    if(!note.HasKey(L"endTime")||note.GetNamedValue(L"endTime").ValueType()!=JsonValueType::Array)note.Insert(L"endTime",note.GetNamedArray(L"startTime"));
                    noteArray.SetAt(ni,note);
                }
                line.Insert(L"notes",noteArray);
                if(!line.HasKey(L"eventLayers")||line.GetNamedValue(L"eventLayers").ValueType()!=JsonValueType::Array)line.Insert(L"eventLayers",JsonArray());
                auto layers=line.GetNamedArray(L"eventLayers");
                line.Insert(L"eventLayers",layers);
                if(!line.HasKey(L"extended")||line.GetNamedValue(L"extended").ValueType()!=JsonValueType::Object)line.Insert(L"extended",JsonObject());
                for(auto key:{L"alphaControl",L"posControl",L"sizeControl",L"skewControl",L"yControl"})
                    if(!line.HasKey(key))line.Insert(key,JsonArray());
                lines.SetAt(i,line);
            }
            root.Insert(L"judgeLineList",lines);
        }

        static ChartDocument Parse(winrt::hstring const& json)
        {
            auto value = JsonValue::Parse(json);
            if (value.ValueType() != JsonValueType::Object)
                throw winrt::hresult_invalid_argument(L"RPE 文件根节点必须是 JSON 对象。");
            ChartDocument document;
            document.root = value.GetObject();
            document.RepairDefaults();
            Ez::PhiEdit::Core::RpeSchema::Normalize(document.root, document.validationMessages);
            return document;
        }

        winrt::hstring Serialize() const { return root.Stringify(); }
        JsonArray Lines() const { return root.GetNamedArray(L"judgeLineList"); }
        std::uint32_t LineCount() const { return Lines().Size(); }
        std::uint32_t NoteCount() const
        {
            std::uint32_t count = 0;
            for (std::uint32_t i = 0; i < LineCount(); ++i)
            {
                auto line = Lines().GetAt(i).GetObject();
                if (line.HasKey(L"notes") && line.GetNamedValue(L"notes").ValueType() == JsonValueType::Array)
                    count += line.GetNamedArray(L"notes").Size();
            }
            return count;
        }

        static double BeatValue(JsonArray const& array)
        {
            if (array.Size() != 3) return 0.0;
            const double whole = array.GetAt(0).GetNumber();
            const double numerator = array.GetAt(1).GetNumber();
            const double denominator = array.GetAt(2).GetNumber();
            return whole + numerator / (denominator == 0.0 ? 1.0 : denominator);
        }

        std::vector<BPM> BpmSegments() const
        {
            std::vector<BPM> result;
            auto values = root.GetNamedArray(L"BPMList");
            for (std::uint32_t i = 0; i < values.Size(); ++i)
            {
                auto item = values.GetAt(i).GetObject();
                if (!item.HasKey(L"bpm") || !item.HasKey(L"startTime")) continue;
                auto time = item.GetNamedArray(L"startTime");
                if (time.Size() != 3) continue;
                result.push_back({ item.GetNamedNumber(L"bpm"), Beats{
                    static_cast<std::int64_t>(time.GetAt(0).GetNumber()),
                    static_cast<std::int64_t>(time.GetAt(1).GetNumber()),
                    static_cast<std::int64_t>(time.GetAt(2).GetNumber()) } });
            }
            return Ez::PhiEdit::Core::NormalizeBpmList(std::move(result));
        }

        double SecondsAtBeat(double beat) const
        {
            return Ez::PhiEdit::Core::BeatsToSeconds(BpmSegments(), Ez::PhiEdit::Core::ToBeats(beat));
        }

        double BeatAtSeconds(double seconds) const
        {
            return Ez::PhiEdit::Core::SecondsToBeats(BpmSegments(), seconds);
        }

        void AddTap(std::uint32_t lineIndex, double beat, double positionX)
        {
            if (lineIndex >= LineCount()) throw std::out_of_range("Judge line index is out of range.");
            auto lines = Lines();
            auto line = lines.GetAt(lineIndex).GetObject();
            JsonArray notes = line.HasKey(L"notes") &&
                line.GetNamedValue(L"notes").ValueType() == JsonValueType::Array
                ? line.GetNamedArray(L"notes") : JsonArray();

            auto normalized = Ez::PhiEdit::Core::ToBeats(beat);
            JsonArray time;
            time.Append(JsonValue::CreateNumberValue(static_cast<double>(normalized.integer)));
            time.Append(JsonValue::CreateNumberValue(static_cast<double>(normalized.numerator)));
            time.Append(JsonValue::CreateNumberValue(static_cast<double>(normalized.denominator)));

            JsonObject note;
            note.Insert(L"above", JsonValue::CreateNumberValue(1));
            note.Insert(L"alpha", JsonValue::CreateNumberValue(255));
            note.Insert(L"startTime", time);
            JsonArray endTime;
            endTime.Append(JsonValue::CreateNumberValue(static_cast<double>(normalized.integer)));
            endTime.Append(JsonValue::CreateNumberValue(static_cast<double>(normalized.numerator)));
            endTime.Append(JsonValue::CreateNumberValue(static_cast<double>(normalized.denominator)));
            note.Insert(L"endTime", endTime);
            note.Insert(L"type", JsonValue::CreateNumberValue(1));
            note.Insert(L"isFake", JsonValue::CreateNumberValue(0));
            note.Insert(L"positionX", JsonValue::CreateNumberValue(positionX));
            note.Insert(L"size", JsonValue::CreateNumberValue(1));
            note.Insert(L"speed", JsonValue::CreateNumberValue(1));
            note.Insert(L"yOffset", JsonValue::CreateNumberValue(0));
            note.Insert(L"visibleTime", JsonValue::CreateNumberValue(999999));
            note.Insert(L"judgeArea", JsonValue::CreateNumberValue(1));
            notes.Append(note);
            line.Insert(L"notes", notes);
            lines.SetAt(lineIndex, line);
            root.Insert(L"judgeLineList", lines);
        }

        static JsonArray MakeTime(double beat)
        {
            auto b = Ez::PhiEdit::Core::ToBeats(beat);
            JsonArray value;
            value.Append(JsonValue::CreateNumberValue(static_cast<double>(b.integer)));
            value.Append(JsonValue::CreateNumberValue(static_cast<double>(b.numerator)));
            value.Append(JsonValue::CreateNumberValue(static_cast<double>(b.denominator)));
            return value;
        }

        JsonObject NoteAt(std::uint32_t lineIndex, std::uint32_t noteIndex) const
        {
            auto lines = Lines();
            if (lineIndex >= lines.Size()) throw std::out_of_range("Judge line index is out of range.");
            auto notes = lines.GetAt(lineIndex).GetObject().GetNamedArray(L"notes");
            if (noteIndex >= notes.Size()) throw std::out_of_range("Note index is out of range.");
            return notes.GetAt(noteIndex).GetObject();
        }

        void AddNote(std::uint32_t lineIndex, double beat, double positionX,
                     std::int32_t type, double durationBeats = 0.0)
        {
            if (lineIndex >= LineCount()) throw std::out_of_range("Judge line index is out of range.");
            if (type < 1 || type > 4) throw std::invalid_argument("Unknown RPE note type.");
            auto lines = Lines();
            auto line = lines.GetAt(lineIndex).GetObject();
            JsonArray notes = line.HasKey(L"notes") &&
                line.GetNamedValue(L"notes").ValueType() == JsonValueType::Array
                ? line.GetNamedArray(L"notes") : JsonArray();
            const double endBeat = type == 2 ? beat + std::max(durationBeats, 0.25) : beat;
            JsonObject note;
            note.Insert(L"above", JsonValue::CreateNumberValue(1));
            note.Insert(L"alpha", JsonValue::CreateNumberValue(255));
            note.Insert(L"startTime", MakeTime(beat));
            note.Insert(L"endTime", MakeTime(endBeat));
            note.Insert(L"type", JsonValue::CreateNumberValue(type));
            note.Insert(L"isFake", JsonValue::CreateNumberValue(0));
            note.Insert(L"positionX", JsonValue::CreateNumberValue(positionX));
            note.Insert(L"size", JsonValue::CreateNumberValue(1));
            note.Insert(L"speed", JsonValue::CreateNumberValue(1));
            note.Insert(L"yOffset", JsonValue::CreateNumberValue(0));
            note.Insert(L"visibleTime", JsonValue::CreateNumberValue(999999));
            note.Insert(L"judgeArea", JsonValue::CreateNumberValue(1));
            notes.Append(note);
            line.Insert(L"notes", notes);
            lines.SetAt(lineIndex, line);
            root.Insert(L"judgeLineList", lines);
        }

        void SetNoteNumber(std::uint32_t lineIndex, std::uint32_t noteIndex,
                           wchar_t const* key, double value)
        {
            static const std::vector<std::wstring> allowed{
                L"alpha", L"positionX", L"size", L"speed", L"yOffset",
                L"visibleTime", L"judgeArea", L"above", L"isFake", L"type"
            };
            if (std::find(allowed.begin(), allowed.end(), key) == allowed.end())
                throw std::invalid_argument("Unsupported note property.");
            auto lines = Lines();
            auto line = lines.GetAt(lineIndex).GetObject();
            auto notes = line.GetNamedArray(L"notes");
            auto note = notes.GetAt(noteIndex).GetObject();
            note.Insert(key, JsonValue::CreateNumberValue(value));
            notes.SetAt(noteIndex, note);
            line.Insert(L"notes", notes);
            lines.SetAt(lineIndex, line);
            root.Insert(L"judgeLineList", lines);
        }

        void SetNoteTime(std::uint32_t lineIndex, std::uint32_t noteIndex,
                         double startBeat, double endBeat)
        {
            auto lines = Lines();
            auto line = lines.GetAt(lineIndex).GetObject();
            auto notes = line.GetNamedArray(L"notes");
            auto note = notes.GetAt(noteIndex).GetObject();
            note.Insert(L"startTime", MakeTime(startBeat));
            note.Insert(L"endTime", MakeTime(std::max(startBeat, endBeat)));
            notes.SetAt(noteIndex, note);
            line.Insert(L"notes", notes);
            lines.SetAt(lineIndex, line);
            root.Insert(L"judgeLineList", lines);
        }

        void DuplicateNote(std::uint32_t lineIndex, std::uint32_t noteIndex, double beatDelta)
        {
            auto lines = Lines();
            auto line = lines.GetAt(lineIndex).GetObject();
            auto notes = line.GetNamedArray(L"notes");
            auto copy = notes.GetAt(noteIndex).GetObject();
            const double start = BeatValue(copy.GetNamedArray(L"startTime")) + beatDelta;
            const double end = BeatValue(copy.GetNamedArray(L"endTime")) + beatDelta;
            copy.Insert(L"startTime", MakeTime(start));
            copy.Insert(L"endTime", MakeTime(end));
            notes.Append(copy);
            line.Insert(L"notes", notes);
            lines.SetAt(lineIndex, line);
            root.Insert(L"judgeLineList", lines);
        }

        void AddJudgeLine()
        {
            auto lines = Lines();
            JsonObject line;
            line.Insert(L"Group", JsonValue::CreateNumberValue(0));
            line.Insert(L"Name", JsonValue::CreateStringValue(L"Untitled"));
            line.Insert(L"Texture", JsonValue::CreateStringValue(L"line.png"));
            line.Insert(L"father", JsonValue::CreateNumberValue(-1));
            line.Insert(L"isCover", JsonValue::CreateNumberValue(1));
            line.Insert(L"zOrder", JsonValue::CreateNumberValue(lines.Size()));
            line.Insert(L"bpmfactor", JsonValue::CreateNumberValue(1));
            JsonArray anchor; anchor.Append(JsonValue::CreateNumberValue(0.5)); anchor.Append(JsonValue::CreateNumberValue(0.5));
            line.Insert(L"anchor", anchor);
            line.Insert(L"rotateWithFather", JsonValue::CreateBooleanValue(false));
            JsonArray layers;
            for (int i = 0; i < 4; ++i) layers.Append(JsonObject());
            line.Insert(L"eventLayers", layers);
            JsonObject extended;
            line.Insert(L"extended", extended);
            line.Insert(L"notes", JsonArray());
            line.Insert(L"alphaControl", JsonArray());
            line.Insert(L"posControl", JsonArray());
            line.Insert(L"sizeControl", JsonArray());
            line.Insert(L"skewControl", JsonArray());
            line.Insert(L"yControl", JsonArray());
            lines.Append(line);
            root.Insert(L"judgeLineList", lines);
        }

        void RemoveJudgeLine(std::uint32_t index)
        {
            auto lines = Lines();
            if (lines.Size() <= 1 || index >= lines.Size()) return;
            lines.RemoveAt(index);
            for (std::uint32_t i = 0; i < lines.Size(); ++i)
            {
                auto line = lines.GetAt(i).GetObject();
                if (!line.HasKey(L"father")) continue;
                auto father = static_cast<std::int32_t>(line.GetNamedNumber(L"father"));
                if (father == static_cast<std::int32_t>(index)) father = -1;
                else if (father > static_cast<std::int32_t>(index)) --father;
                line.Insert(L"father", JsonValue::CreateNumberValue(father));
                lines.SetAt(i, line);
            }
            root.Insert(L"judgeLineList", lines);
        }

        void AddNumberEvent(std::uint32_t lineIndex, std::uint32_t layerIndex,
                            wchar_t const* type, double startBeat, double endBeat,
                            double startValue, double endValue, std::int32_t easing = 1)
        {
            static const std::vector<std::wstring> allowed{
                L"moveX",L"moveY",L"rotate",L"alpha",L"speed",L"scaleX",L"scaleY",L"paint",L"incline"
            };
            if (std::find(allowed.begin(), allowed.end(), type) == allowed.end())
                throw std::invalid_argument("Unsupported numeric event type.");
            auto lines = Lines();
            auto line = lines.GetAt(lineIndex).GetObject();
            const bool extended = std::wstring(type) == L"scaleX" || std::wstring(type) == L"scaleY" ||
                                  std::wstring(type) == L"paint" || std::wstring(type) == L"incline";
            JsonObject layer;
            JsonArray layers;
            std::wstring key = std::wstring(type) + L"Events";
            if (extended)
            {
                layer = line.HasKey(L"extended") ? line.GetNamedObject(L"extended") : JsonObject();
            }
            else
            {
                layers = line.GetNamedArray(L"eventLayers");
                if (layerIndex >= layers.Size()) throw std::out_of_range("Event layer index is out of range.");
                layer = layers.GetAt(layerIndex).GetObject();
            }
            JsonArray events = layer.HasKey(key) ? layer.GetNamedArray(key) : JsonArray();
            JsonObject event;
            event.Insert(L"bezier", JsonValue::CreateNumberValue(0));
            JsonArray bezier; bezier.Append(JsonValue::CreateNumberValue(0)); bezier.Append(JsonValue::CreateNumberValue(0));
            bezier.Append(JsonValue::CreateNumberValue(1)); bezier.Append(JsonValue::CreateNumberValue(1));
            event.Insert(L"bezierPoints", bezier);
            event.Insert(L"easingLeft", JsonValue::CreateNumberValue(0));
            event.Insert(L"easingRight", JsonValue::CreateNumberValue(1));
            event.Insert(L"easingType", JsonValue::CreateNumberValue(easing));
            event.Insert(L"start", JsonValue::CreateNumberValue(startValue));
            event.Insert(L"end", JsonValue::CreateNumberValue(endValue));
            event.Insert(L"startTime", MakeTime(startBeat));
            event.Insert(L"endTime", MakeTime(std::max(startBeat, endBeat)));
            event.Insert(L"linkgroup", JsonValue::CreateNumberValue(0));
            event.Insert(L"isDisabled", JsonValue::CreateBooleanValue(false));
            events.Append(event);
            layer.Insert(key, events);
            if (extended) line.Insert(L"extended", layer);
            else { layers.SetAt(layerIndex, layer); line.Insert(L"eventLayers", layers); }
            lines.SetAt(lineIndex, line);
            root.Insert(L"judgeLineList", lines);
        }

        void AddColorEvent(std::uint32_t lineIndex,double startBeat,double endBeat,
                           std::array<double,3> const& start,std::array<double,3> const& end)
        {
            auto lines=Lines();auto line=lines.GetAt(lineIndex).GetObject();
            auto ext=line.HasKey(L"extended")?line.GetNamedObject(L"extended"):JsonObject();
            auto events=ext.HasKey(L"colorEvents")?ext.GetNamedArray(L"colorEvents"):JsonArray();
            JsonObject event;event.Insert(L"bezier",JsonValue::CreateNumberValue(0));
            JsonArray points;points.Append(JsonValue::CreateNumberValue(0));points.Append(JsonValue::CreateNumberValue(0));points.Append(JsonValue::CreateNumberValue(1));points.Append(JsonValue::CreateNumberValue(1));
            event.Insert(L"bezierPoints",points);event.Insert(L"easingLeft",JsonValue::CreateNumberValue(0));event.Insert(L"easingRight",JsonValue::CreateNumberValue(1));event.Insert(L"easingType",JsonValue::CreateNumberValue(1));
            JsonArray a,b;for(auto v:start)a.Append(JsonValue::CreateNumberValue(v));for(auto v:end)b.Append(JsonValue::CreateNumberValue(v));
            event.Insert(L"start",a);event.Insert(L"end",b);event.Insert(L"startTime",MakeTime(startBeat));event.Insert(L"endTime",MakeTime(std::max(startBeat,endBeat)));
            event.Insert(L"linkgroup",JsonValue::CreateNumberValue(0));event.Insert(L"isDisabled",JsonValue::CreateBooleanValue(false));
            events.Append(event);ext.Insert(L"colorEvents",events);line.Insert(L"extended",ext);lines.SetAt(lineIndex,line);root.Insert(L"judgeLineList",lines);
        }

        void AddTextEvent(std::uint32_t lineIndex,double startBeat,double endBeat,
                          winrt::hstring const& start,winrt::hstring const& end)
        {
            auto lines=Lines();auto line=lines.GetAt(lineIndex).GetObject();
            auto ext=line.HasKey(L"extended")?line.GetNamedObject(L"extended"):JsonObject();
            auto events=ext.HasKey(L"textEvents")?ext.GetNamedArray(L"textEvents"):JsonArray();
            JsonObject event;event.Insert(L"bezier",JsonValue::CreateNumberValue(0));
            JsonArray points;points.Append(JsonValue::CreateNumberValue(0));points.Append(JsonValue::CreateNumberValue(0));points.Append(JsonValue::CreateNumberValue(1));points.Append(JsonValue::CreateNumberValue(1));
            event.Insert(L"bezierPoints",points);event.Insert(L"easingLeft",JsonValue::CreateNumberValue(0));event.Insert(L"easingRight",JsonValue::CreateNumberValue(1));event.Insert(L"easingType",JsonValue::CreateNumberValue(1));
            event.Insert(L"start",JsonValue::CreateStringValue(start));event.Insert(L"end",JsonValue::CreateStringValue(end));
            event.Insert(L"startTime",MakeTime(startBeat));event.Insert(L"endTime",MakeTime(std::max(startBeat,endBeat)));
            event.Insert(L"linkgroup",JsonValue::CreateNumberValue(0));event.Insert(L"isDisabled",JsonValue::CreateBooleanValue(false));
            events.Append(event);ext.Insert(L"textEvents",events);line.Insert(L"extended",ext);lines.SetAt(lineIndex,line);root.Insert(L"judgeLineList",lines);
        }

        void SetMetaString(wchar_t const* key, winrt::hstring const& value)
        {
            auto meta = root.HasKey(L"META") ? root.GetNamedObject(L"META") : JsonObject();
            meta.Insert(key, JsonValue::CreateStringValue(value));
            root.Insert(L"META", meta);
        }

        void SetMetaNumber(wchar_t const* key, double value)
        {
            auto meta = root.HasKey(L"META") ? root.GetNamedObject(L"META") : JsonObject();
            meta.Insert(key, JsonValue::CreateNumberValue(value));
            root.Insert(L"META", meta);
        }

        void AddBpm(double beat, double bpm)
        {
            if (!std::isfinite(bpm) || bpm <= 0) throw std::invalid_argument("BPM must be positive.");
            auto values = root.GetNamedArray(L"BPMList");
            JsonObject item;
            item.Insert(L"bpm", JsonValue::CreateNumberValue(bpm));
            item.Insert(L"startTime", MakeTime(beat));
            values.Append(item);
            std::vector<JsonObject> sorted;
            for (std::uint32_t i=0;i<values.Size();++i) sorted.push_back(values.GetAt(i).GetObject());
            std::stable_sort(sorted.begin(),sorted.end(),[](auto const& a,auto const& b){
                return BeatValue(a.GetNamedArray(L"startTime")) < BeatValue(b.GetNamedArray(L"startTime"));
            });
            JsonArray output; for(auto const& v:sorted) output.Append(v);
            root.Insert(L"BPMList",output);
        }

        void AddBlockArea(double startBeat, double endBeat, double left, double bottom, double right, double top)
        {
            auto areas = root.HasKey(L"blockAreaList") ? root.GetNamedArray(L"blockAreaList") : JsonArray();
            JsonObject area;
            area.Insert(L"Name", JsonValue::CreateStringValue(L"噪域"));
            area.Insert(L"appearTime", MakeTime(startBeat));
            area.Insert(L"disappearTime", MakeTime(endBeat));
            JsonObject bottomLeft; bottomLeft.Insert(L"x",JsonValue::CreateNumberValue(left)); bottomLeft.Insert(L"y",JsonValue::CreateNumberValue(bottom));
            JsonObject topRight; topRight.Insert(L"x",JsonValue::CreateNumberValue(right)); topRight.Insert(L"y",JsonValue::CreateNumberValue(top));
            area.Insert(L"bottomLeft", bottomLeft);
            area.Insert(L"topRight", topRight);
            area.Insert(L"editorPositionX", JsonValue::CreateNumberValue(0));
            area.Insert(L"isInvert", JsonValue::CreateBooleanValue(false));
            area.Insert(L"activeIntervals", JsonArray());
            area.Insert(L"moveXEvents", JsonArray()); area.Insert(L"moveYEvents", JsonArray());
            area.Insert(L"rotateEvents", JsonArray()); area.Insert(L"scaleXEvents", JsonArray()); area.Insert(L"scaleYEvents", JsonArray());
            areas.Append(area); root.Insert(L"blockAreaList", areas);
        }

        std::vector<winrt::hstring> Validate() const
        {
            std::vector<winrt::hstring> errors;
            if (!root) { errors.push_back(L"谱面根节点为空。"); return errors; }
            if (!root.HasKey(L"BPMList") || root.GetNamedValue(L"BPMList").ValueType()!=JsonValueType::Array)
                errors.push_back(L"BPMList 必须是数组。");
            if (!root.HasKey(L"judgeLineList") || root.GetNamedValue(L"judgeLineList").ValueType()!=JsonValueType::Array)
                errors.push_back(L"judgeLineList 必须是数组。");
            else
            {
                auto lines=Lines();
                if(lines.Size()==0) errors.push_back(L"谱面至少需要一条判定线。");
                for(std::uint32_t i=0;i<lines.Size();++i)
                {
                    auto line=lines.GetAt(i).GetObject();
                    if(!line.HasKey(L"notes") || line.GetNamedValue(L"notes").ValueType()!=JsonValueType::Array)
                        errors.push_back(L"判定线 "+winrt::to_hstring(i)+L" 缺少 notes 数组。");
                    else
                    {
                        auto notes=line.GetNamedArray(L"notes");
                        for(std::uint32_t n=0;n<notes.Size();++n)
                        {
                            auto note=notes.GetAt(n).GetObject();
                            if(!note.HasKey(L"startTime") || note.GetNamedValue(L"startTime").ValueType()!=JsonValueType::Array)
                                errors.push_back(L"判定线 "+winrt::to_hstring(i)+L" 的音符 "+winrt::to_hstring(n)+L" 缺少 startTime。");
                            if(!note.HasKey(L"type") || note.GetNamedNumber(L"type")<1 || note.GetNamedNumber(L"type")>4)
                                errors.push_back(L"判定线 "+winrt::to_hstring(i)+L" 的音符 "+winrt::to_hstring(n)+L" 类型无效。");
                        }
                    }
                    if(line.HasKey(L"father"))
                    {
                        auto father=static_cast<std::int32_t>(line.GetNamedNumber(L"father"));
                        if(father>=static_cast<std::int32_t>(lines.Size()) || father==static_cast<std::int32_t>(i))
                            errors.push_back(L"判定线 "+winrt::to_hstring(i)+L" 的父线索引无效。");
                    }
                }
            }
            return errors;
        }

        void RemoveNote(std::uint32_t lineIndex, std::uint32_t noteIndex)
        {
            auto lines = Lines();
            if (lineIndex >= lines.Size()) return;
            auto line = lines.GetAt(lineIndex).GetObject();
            if (!line.HasKey(L"notes")) return;
            auto notes = line.GetNamedArray(L"notes");
            if (noteIndex >= notes.Size()) return;
            notes.RemoveAt(noteIndex);
            line.Insert(L"notes", notes);
            lines.SetAt(lineIndex, line);
            root.Insert(L"judgeLineList", lines);
        }
    };
}
