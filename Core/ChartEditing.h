#pragma once
// Batch editing and fill operations corresponding to the upstream renderer managers.
#include "RpeModel.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace Ez::PhiEdit::Core
{
    struct NoteLocation final { std::size_t line{0}, note{0}; };

    inline void SetEventDisabled(Chart& chart, const std::vector<NoteLocation>& /*unused*/,
        bool /*disabled*/) = delete;

    template<class T>
    inline std::size_t SetEventsDisabled(std::vector<Event<T>>& events, bool disabled)
    {
        std::size_t changed = 0;
        for (auto& event : events)
            if (event.isDisabled != disabled) { event.isDisabled = disabled; ++changed; }
        return changed;
    }

    inline std::size_t SetSelectedEventsDisabled(Chart& chart, bool disabled)
    {
        std::size_t changed = 0;
        auto update = [&](auto& events) { changed += SetEventsDisabled(events, disabled); };
        for (auto& line : chart.judgeLineList)
        {
            for (auto& layer : line.eventLayers)
            {
                update(layer.moveXEvents); update(layer.moveYEvents); update(layer.rotateEvents);
                update(layer.alphaEvents); update(layer.speedEvents);
            }
            update(line.extended.scaleXEvents); update(line.extended.scaleYEvents);
            update(line.extended.colorEvents); update(line.extended.paintEvents);
            update(line.extended.textEvents); update(line.extended.inclineEvents);
        }
        for (auto& area : chart.blockAreaList)
        {
            update(area.moveXEvents); update(area.moveYEvents); update(area.rotateEvents);
            update(area.scaleXEvents); update(area.scaleYEvents);
        }
        return changed;
    }

    inline void TranslateNote(Note& note, double beatDelta, double positionDelta = 0.0, double yDelta = 0.0)
    {
        if (!std::isfinite(beatDelta) || !std::isfinite(positionDelta) || !std::isfinite(yDelta))
            throw std::invalid_argument("Note translation must be finite.");
        note.startTime = ToBeats(note.startTime.ToDouble() + beatDelta);
        note.endTime = ToBeats(note.endTime.ToDouble() + beatDelta);
        if (CompareBeats(note.endTime, note.startTime) < 0) note.endTime = note.startTime;
        note.positionX += positionDelta;
        note.yOffset += yDelta;
    }

    inline std::size_t TranslateNotes(Chart& chart, const std::vector<NoteLocation>& locations,
        double beatDelta, double positionDelta = 0.0, double yDelta = 0.0)
    {
        std::size_t changed = 0;
        for (const auto& location : locations)
        {
            if (location.line >= chart.judgeLineList.size()) continue;
            auto& notes = chart.judgeLineList[location.line].notes;
            if (location.note >= notes.size()) continue;
            TranslateNote(notes[location.note], beatDelta, positionDelta, yDelta);
            ++changed;
        }
        if (changed) chart.CalculateSeconds();
        return changed;
    }

    inline std::size_t FillNotes(Chart& chart, std::size_t lineIndex, const Note& prototype,
        double startBeat, double endBeat, double intervalBeats, std::size_t maximumCount = 10000)
    {
        if (lineIndex >= chart.judgeLineList.size()) throw std::out_of_range("Judge line index is out of range.");
        if (!std::isfinite(startBeat) || !std::isfinite(endBeat) ||
            !std::isfinite(intervalBeats) || intervalBeats <= 0 || endBeat < startBeat)
            throw std::invalid_argument("Invalid note fill range or interval.");
        const auto count = static_cast<std::size_t>(std::floor((endBeat - startBeat) / intervalBeats + 1e-9)) + 1;
        if (count > maximumCount) throw std::length_error("Note fill exceeds the configured safety limit.");
        auto& notes = chart.judgeLineList[lineIndex].notes;
        const double duration = std::max(0.0, prototype.endTime.ToDouble() - prototype.startTime.ToDouble());
        for (std::size_t i = 0; i < count; ++i)
        {
            Note copy = prototype;
            const double beat = startBeat + static_cast<double>(i) * intervalBeats;
            copy.startTime = ToBeats(beat);
            copy.endTime = ToBeats(beat + duration);
            copy.judgeLineNumber = static_cast<std::int32_t>(lineIndex);
            copy.noteNumber = static_cast<std::int32_t>(notes.size());
            copy.id = std::to_string(lineIndex) + "-fill-" + std::to_string(copy.noteNumber);
            copy.hitSeconds.reset(); copy.prejudgedSeconds.reset();
            copy.cachedIsJudged = copy.missed = copy.holdJudged = false;
            notes.push_back(std::move(copy));
        }
        std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
            return CompareBeats(a.startTime, b.startTime) < 0;
        });
        chart.CalculateSeconds();
        return count;
    }

    template<class T>
    inline std::size_t FillEvents(std::vector<Event<T>>& events, const Event<T>& prototype,
        double startBeat, double endBeat, double intervalBeats, std::size_t maximumCount = 10000)
    {
        if (!std::isfinite(startBeat) || !std::isfinite(endBeat) ||
            !std::isfinite(intervalBeats) || intervalBeats <= 0 || endBeat < startBeat)
            throw std::invalid_argument("Invalid event fill range or interval.");
        const auto count = static_cast<std::size_t>(std::floor((endBeat - startBeat) / intervalBeats + 1e-9)) + 1;
        if (count > maximumCount) throw std::length_error("Event fill exceeds the configured safety limit.");
        const double duration = std::max(0.0, prototype.endTime.ToDouble() - prototype.startTime.ToDouble());
        for (std::size_t i = 0; i < count; ++i)
        {
            auto copy = prototype;
            const double beat = startBeat + static_cast<double>(i) * intervalBeats;
            copy.startTime = ToBeats(beat);
            copy.endTime = ToBeats(beat + duration);
            copy.cachedStartSeconds = copy.cachedEndSeconds = 0;
            copy.isDisabled = false;
            events.push_back(std::move(copy));
        }
        std::stable_sort(events.begin(), events.end(), [](const auto& a, const auto& b) {
            return CompareBeats(a.startTime, b.startTime) < 0;
        });
        return count;
    }

    inline std::size_t DeleteNotes(Chart& chart, std::vector<NoteLocation> locations)
    {
        std::sort(locations.begin(), locations.end(), [](const auto& a, const auto& b) {
            return a.line != b.line ? a.line > b.line : a.note > b.note;
        });
        std::size_t removed = 0;
        for (const auto& location : locations)
        {
            if (location.line >= chart.judgeLineList.size()) continue;
            auto& notes = chart.judgeLineList[location.line].notes;
            if (location.note >= notes.size()) continue;
            notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(location.note));
            ++removed;
        }
        if (removed) chart.CalculateSeconds();
        return removed;
    }
}
