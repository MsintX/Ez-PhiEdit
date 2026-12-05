#pragma once
// Batch editing and fill operations corresponding to the upstream renderer managers.
#include "RpeModel.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace Ez::PhiEdit::Core
{
    struct NoteLocation final { std::size_t line{0}, note{0}; };

    template<class T>
    inline std::size_t SetEventsDisabled(std::vector<Event<T>>& events, bool disabled)
    {
        std::size_t changed = 0;
        for (auto& event : events)
            if (event.isDisabled != disabled) { event.isDisabled = disabled; ++changed; }
        return changed;
    }

    inline std::size_t SetAllEventsDisabled(Chart& chart, bool disabled)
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

    inline void TranslateNote(Note& note,double beatDelta,double positionDelta,double yDelta);

    enum class EventTrack : std::uint8_t
    {
        MoveX, MoveY, Rotate, Alpha, Speed, ScaleX, ScaleY, Color, Paint, Text, Incline,
        BlockMoveX, BlockMoveY, BlockRotate, BlockScaleX, BlockScaleY
    };
    struct EventLocation final { std::size_t owner{0}, layer{0}, event{0}; EventTrack track{EventTrack::MoveX}; };

    template<class Events> inline bool SetEventDisabledAt(Events& events,std::size_t index,bool disabled)
    {
        if(index>=events.size())return false;
        events[index].isDisabled=disabled;return true;
    }
    template<class Events> inline bool DeleteEventAt(Events& events,std::size_t index)
    {
        if(index>=events.size())return false;
        events.erase(events.begin()+static_cast<std::ptrdiff_t>(index));return true;
    }
    template<class Events> inline bool ShiftEventAt(Events& events,std::size_t index,double beatDelta)
    {
        if(index>=events.size())return false;
        auto& event=events[index];
        event.startTime=ToBeats(event.startTime.ToDouble()+beatDelta);
        event.endTime=ToBeats(event.endTime.ToDouble()+beatDelta);
        return true;
    }
    template<class Operation> inline std::size_t VisitEventLocation(Chart& chart,EventLocation const&location,Operation operation)
    {
        auto apply=[&](auto&events){return operation(events,location.event)?std::size_t{1}:std::size_t{0};};
        const auto track=location.track;
        if(track==EventTrack::BlockMoveX||track==EventTrack::BlockMoveY||track==EventTrack::BlockRotate||track==EventTrack::BlockScaleX||track==EventTrack::BlockScaleY){
            if(location.owner>=chart.blockAreaList.size())return 0;
            auto& area=chart.blockAreaList[location.owner];
            switch(track){case EventTrack::BlockMoveX:return apply(area.moveXEvents);case EventTrack::BlockMoveY:return apply(area.moveYEvents);
            case EventTrack::BlockRotate:return apply(area.rotateEvents);case EventTrack::BlockScaleX:return apply(area.scaleXEvents);
            case EventTrack::BlockScaleY:return apply(area.scaleYEvents);default:return 0;}
        }
        if(location.owner>=chart.judgeLineList.size())return 0;
        auto& line=chart.judgeLineList[location.owner];
        switch(track){
        case EventTrack::MoveX:case EventTrack::MoveY:case EventTrack::Rotate:case EventTrack::Alpha:case EventTrack::Speed:{
            if(location.layer>=line.eventLayers.size())return 0;
            auto& layer=line.eventLayers[location.layer];
            switch(track){case EventTrack::MoveX:return apply(layer.moveXEvents);case EventTrack::MoveY:return apply(layer.moveYEvents);
            case EventTrack::Rotate:return apply(layer.rotateEvents);case EventTrack::Alpha:return apply(layer.alphaEvents);
            case EventTrack::Speed:return apply(layer.speedEvents);default:return 0;}
        }
        case EventTrack::ScaleX:return apply(line.extended.scaleXEvents);
        case EventTrack::ScaleY:return apply(line.extended.scaleYEvents);
        case EventTrack::Color:return apply(line.extended.colorEvents);
        case EventTrack::Paint:return apply(line.extended.paintEvents);
        case EventTrack::Text:return apply(line.extended.textEvents);
        case EventTrack::Incline:return apply(line.extended.inclineEvents);
        default:return 0;
        }
    }
    inline std::size_t SetSelectedEventsDisabled(Chart&chart,std::vector<EventLocation> const&locations,bool disabled)
    {
        std::size_t changed=0;
        for(auto const&location:locations)changed+=VisitEventLocation(chart,location,[&](auto&events,std::size_t index){
            if(index>=events.size()||events[index].isDisabled==disabled)return false;
            events[index].isDisabled=disabled;return true;
        });
        return changed;
    }
    inline std::size_t ShiftSelectedEvents(Chart&chart,std::vector<EventLocation> const&locations,double beatDelta)
    {
        if(!std::isfinite(beatDelta))throw std::invalid_argument("Event shift must be finite.");
        std::size_t changed=0;
        for(auto const&location:locations)changed+=VisitEventLocation(chart,location,[&](auto&events,std::size_t index){return ShiftEventAt(events,index,beatDelta);});
        if(changed)chart.CalculateSeconds();
        return changed;
    }
    inline std::size_t DeleteSelectedEvents(Chart&chart,std::vector<EventLocation> locations)
    {
        std::stable_sort(locations.begin(),locations.end(),[](auto const&a,auto const&b){
            if(a.track!=b.track)return a.track>b.track;
            if(a.owner!=b.owner)return a.owner>b.owner;
            if(a.layer!=b.layer)return a.layer>b.layer;
            return a.event>b.event;
        });
        std::size_t removed=0;
        for(auto const&location:locations)removed+=VisitEventLocation(chart,location,[](auto&events,std::size_t index){return DeleteEventAt(events,index);});
        if(removed)chart.CalculateSeconds();
        return removed;
    }
    inline std::vector<NoteLocation> DuplicateNotes(Chart&chart,std::vector<NoteLocation> locations,
        double beatDelta,double positionDelta=0.0,double yDelta=0.0)
    {
        std::vector<std::pair<std::size_t,Note>> copies;
        for(auto const&location:locations){
            if(location.line>=chart.judgeLineList.size())continue;
            auto const&notes=chart.judgeLineList[location.line].notes;
            if(location.note>=notes.size())continue;
            auto copy=notes[location.note];TranslateNote(copy,beatDelta,positionDelta,yDelta);
            copies.emplace_back(location.line,std::move(copy));
        }
        std::vector<NoteLocation> result;
        for(auto&entry:copies){
            const auto lineIndex=entry.first;
            auto&notes=chart.judgeLineList[lineIndex].notes;
            auto copy=std::move(entry.second);
            copy.noteNumber=static_cast<std::int32_t>(notes.size());
            copy.id=copy.id.empty()?"duplicate-"+std::to_string(copy.noteNumber):copy.id+"-copy-"+std::to_string(copy.noteNumber);
            copy.hitSeconds.reset();copy.prejudgedSeconds.reset();copy.cachedIsJudged=copy.missed=copy.holdJudged=false;
            const auto id=copy.id;notes.push_back(std::move(copy));
            std::stable_sort(notes.begin(),notes.end(),[](auto const&a,auto const&b){return CompareBeats(a.startTime,b.startTime)<0;});
            auto found=std::find_if(notes.begin(),notes.end(),[&](auto const&n){return n.id==id;});
            if(found!=notes.end())result.push_back({lineIndex,static_cast<std::size_t>(std::distance(notes.begin(),found))});
        }
        for(std::size_t li=0;li<chart.judgeLineList.size();++li)
            for(std::size_t ni=0;ni<chart.judgeLineList[li].notes.size();++ni){
                chart.judgeLineList[li].notes[ni].judgeLineNumber=static_cast<std::int32_t>(li);
                chart.judgeLineList[li].notes[ni].noteNumber=static_cast<std::int32_t>(ni);
            }
        if(!result.empty())chart.CalculateSeconds();
        return result;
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
