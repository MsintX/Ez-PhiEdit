#pragma once

// UWP JSON document adapter. Keeps unknown RPE properties intact by editing
// the original JsonObject rather than rebuilding the document from a partial model.
#include "Beats.h"
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace Ez::PhiEdit::Uwp
{
    using namespace winrt::Windows::Data::Json;
    using Ez::PhiEdit::Core::Beats;
    using Ez::PhiEdit::Core::BPM;

    struct ChartDocument final
    {
        JsonObject root{ nullptr };

        static ChartDocument Parse(winrt::hstring const& json)
        {
            auto value = JsonValue::Parse(json);
            if (value.ValueType() != JsonValueType::Object)
                throw winrt::hresult_invalid_argument(L"RPE 文件根节点必须是 JSON 对象。");
            ChartDocument document;
            document.root = value.GetObject();
            if (!document.root.HasKey(L"BPMList") ||
                document.root.GetNamedValue(L"BPMList").ValueType() != JsonValueType::Array)
                throw winrt::hresult_invalid_argument(L"谱面缺少 BPMList 数组。");
            if (!document.root.HasKey(L"judgeLineList") ||
                document.root.GetNamedValue(L"judgeLineList").ValueType() != JsonValueType::Array)
                throw winrt::hresult_invalid_argument(L"谱面缺少 judgeLineList 数组。");
            if (document.root.GetNamedArray(L"judgeLineList").Size() == 0)
                throw winrt::hresult_invalid_argument(L"谱面至少需要一条判定线。");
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
