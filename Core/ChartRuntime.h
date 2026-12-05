#pragma once
// Native C++ chart evaluation and frame generation.
// Porting basis: PhiEdit-2573/src/models/rpe/{chart,judgeLine,event}.ts
// and src/managers/renderer/chartRenderer.ts. MIT attribution is retained
// in THIRD_PARTY_PORTING.md.
#include "RpeModel.h"
#include "EventEvaluation.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

namespace Ez::PhiEdit::Core
{
    struct LineRenderState final
    {
        double x{0}, y{0}, rotation{0}, alpha{255};
        double scaleX{1}, scaleY{1}, paint{0}, incline{0}, floorPosition{0};
        Color color{255,255,255};
        std::string text;
        bool parentCycle{false};
    };

    struct NoteRenderState final
    {
        std::size_t lineIndex{0}, noteIndex{0};
        NoteType type{NoteType::Tap};
        double x{0}, y{0}, rotation{0}, alpha{255}, size{1};
        double secondsToHit{0}, holdEndX{0}, holdEndY{0};
        bool above{true}, fake{false}, highlighted{false};
        std::optional<Color> tint;
    };

    struct ChartFrame final
    {
        double seconds{0};
        std::vector<LineRenderState> judgeLines;
        std::vector<NoteRenderState> notes;
    };

    template<class T>
    inline T SampleEventTrack(const std::vector<Event<T>>& events, double seconds, T fallback)
    {
        T value = std::move(fallback);
        for (const auto& event : events)
        {
            if (event.isDisabled) continue;
            if (seconds < event.cachedStartSeconds) break;
            if (seconds <= event.cachedEndSeconds)
            {
                if constexpr (std::is_same_v<T, double>)
                    return InterpolateNumberEventValue(event, seconds);
                else if constexpr (std::is_same_v<T, Color>)
                    return InterpolateColorEventValue(event, seconds);
                else if constexpr (std::is_same_v<T, std::string>)
                    return InterpolateTextEventValue(event, seconds);
                else
                    return event.end;
            }
            value = event.end;
        }
        return value;
    }

    inline double SampleLayerSpeed(const EventLayer& layer, double seconds)
    {
        return SampleEventTrack(layer.speedEvents, seconds, 0.0);
    }

    inline double IntegrateLayerSpeed(const EventLayer& layer, double from, double to, int steps = 64)
    {
        if (steps < 2) steps = 2;
        if (steps % 2) ++steps;
        const double h = (to - from) / steps;
        double sum = SampleLayerSpeed(layer, from) + SampleLayerSpeed(layer, to);
        for (int i = 1; i < steps; ++i)
            sum += (i % 2 ? 4.0 : 2.0) * SampleLayerSpeed(layer, from + i * h);
        return sum * h / 3.0 * 120.0;
    }

    class ChartRuntime final
    {
        static LineRenderState EvaluateLineRecursive(
            const Chart& chart, std::size_t index, double seconds,
            std::vector<std::uint8_t>& marks, std::vector<LineRenderState>& cache)
        {
            if (index >= chart.judgeLineList.size()) return {};
            if (marks[index] == 2) return cache[index];
            if (marks[index] == 1)
            {
                LineRenderState cycle;
                cycle.parentCycle = true;
                return cycle;
            }

            marks[index] = 1;
            const auto& line = chart.judgeLineList[index];
            LineRenderState state;
            for (const auto& layer : line.eventLayers)
            {
                state.x += SampleEventTrack(layer.moveXEvents, seconds, 0.0);
                state.y += SampleEventTrack(layer.moveYEvents, seconds, 0.0);
                state.rotation += SampleEventTrack(layer.rotateEvents, seconds, 0.0);
                state.alpha += SampleEventTrack(layer.alphaEvents, seconds, 0.0);
                state.floorPosition += IntegrateLayerSpeed(layer, 0.0, seconds);
            }

            state.scaleX = SampleEventTrack(line.extended.scaleXEvents, seconds, 1.0);
            state.scaleY = SampleEventTrack(line.extended.scaleYEvents, seconds, 1.0);
            state.paint = SampleEventTrack(line.extended.paintEvents, seconds, 0.0);
            state.incline = SampleEventTrack(line.extended.inclineEvents, seconds, 0.0);
            state.color = SampleEventTrack(line.extended.colorEvents, seconds, Color{255,255,255});
            state.text = SampleEventTrack(line.extended.textEvents, seconds, std::string{});
            state.alpha = std::clamp(state.alpha, 0.0, 255.0);

            if (line.father >= 0 && static_cast<std::size_t>(line.father) < chart.judgeLineList.size()
                && static_cast<std::size_t>(line.father) != index)
            {
                const auto parent = EvaluateLineRecursive(chart, static_cast<std::size_t>(line.father), seconds, marks, cache);
                const double radians = parent.rotation * 3.14159265358979323846 / 180.0;
                const double c = std::cos(radians), s = std::sin(radians);
                const double localX = state.x * parent.scaleX;
                const double localY = state.y * parent.scaleY;
                state.x = parent.x + localX * c - localY * s;
                state.y = parent.y + localX * s + localY * c;
                state.alpha = state.alpha * parent.alpha / 255.0;
                state.scaleX *= parent.scaleX;
                state.scaleY *= parent.scaleY;
                if (line.rotateWithFather) state.rotation += parent.rotation;
                state.parentCycle = parent.parentCycle;
            }

            marks[index] = 2;
            cache[index] = state;
            return state;
        }

    public:
        [[nodiscard]] static LineRenderState EvaluateJudgeLine(const Chart& chart, std::size_t lineIndex, double seconds)
        {
            std::vector<std::uint8_t> marks(chart.judgeLineList.size(), 0);
            std::vector<LineRenderState> cache(chart.judgeLineList.size());
            return EvaluateLineRecursive(chart, lineIndex, seconds, marks, cache);
        }

        [[nodiscard]] static ChartFrame BuildFrame(
            const Chart& chart, double seconds,
            double viewportLeft = -675.0, double viewportRight = 675.0,
            double lookAheadSeconds = 8.0, double lookBehindSeconds = 1.0)
        {
            ChartFrame frame;
            frame.seconds = seconds;
            frame.judgeLines.resize(chart.judgeLineList.size());
            std::vector<std::uint8_t> marks(chart.judgeLineList.size(), 0);
            for (std::size_t i = 0; i < chart.judgeLineList.size(); ++i)
                frame.judgeLines[i] = EvaluateLineRecursive(chart, i, seconds, marks, frame.judgeLines);

            for (std::size_t li = 0; li < chart.judgeLineList.size(); ++li)
            {
                const auto& line = chart.judgeLineList[li];
                const auto& pose = frame.judgeLines[li];
                for (std::size_t ni = 0; ni < line.notes.size(); ++ni)
                {
                    const auto& note = line.notes[ni];
                    const double delta = note.cachedStartSeconds - seconds;
                    const double endDelta = note.cachedEndSeconds - seconds;
                    if (delta > lookAheadSeconds || endDelta < -lookBehindSeconds) continue;
                    const double direction = note.above == NoteAbove::Above ? 1.0 : -1.0;
                    double travel = 0, holdTravel = 0;
                    for (const auto& layer : line.eventLayers)
                    {
                        travel += IntegrateLayerSpeed(layer, seconds, note.cachedStartSeconds);
                        if (note.type == NoteType::Hold)
                            holdTravel += IntegrateLayerSpeed(layer, seconds, note.cachedEndSeconds);
                    }
                    const double radians = pose.rotation * 3.14159265358979323846 / 180.0;
                    const double c = std::cos(radians), s = std::sin(radians);
                    const double localX = note.positionX * pose.scaleX;
                    const double localY = (note.yOffset + direction * travel * note.speed) * pose.scaleY;
                    const double x = pose.x + localX * c - localY * s;
                    const double y = pose.y + localX * s + localY * c;
                    if (x < viewportLeft || x > viewportRight) continue;
                    const double holdLocalY = (note.yOffset + direction * holdTravel * note.speed) * pose.scaleY;
                    NoteRenderState rendered;
                    rendered.lineIndex = li;
                    rendered.noteIndex = ni;
                    rendered.type = note.type;
                    rendered.x = x;
                    rendered.y = y;
                    rendered.holdEndX = pose.x + localX * c - holdLocalY * s;
                    rendered.holdEndY = pose.y + localX * s + holdLocalY * c;
                    rendered.rotation = pose.rotation;
                    rendered.alpha = std::clamp(pose.alpha * note.alpha / 255.0, 0.0, 255.0);
                    rendered.size = note.size * std::sqrt(std::abs(pose.scaleX * pose.scaleY));
                    rendered.secondsToHit = delta;
                    rendered.above = note.above == NoteAbove::Above;
                    rendered.fake = note.isFake == NoteFake::Fake;
                    rendered.highlighted = note.highlight;
                    rendered.tint = note.tint;
                    frame.notes.push_back(std::move(rendered));
                }
            }
            std::stable_sort(frame.notes.begin(), frame.notes.end(), [](const auto& a, const auto& b) {
                return a.secondsToHit > b.secondsToHit;
            });
            return frame;
        }

        [[nodiscard]] static std::vector<const Note*> GetVisibleNotes(
            const Chart& chart, double seconds, double beforeSeconds = 1.0, double afterSeconds = 8.0)
        {
            std::vector<const Note*> result;
            for (const auto& line : chart.judgeLineList)
                for (const auto& note : line.notes)
                    if (note.cachedStartSeconds >= seconds - beforeSeconds &&
                        note.cachedStartSeconds <= seconds + afterSeconds)
                        result.push_back(&note);
            std::stable_sort(result.begin(), result.end(), [](const Note* a, const Note* b) {
                return a->cachedStartSeconds < b->cachedStartSeconds;
            });
            return result;
        }
    };
}
