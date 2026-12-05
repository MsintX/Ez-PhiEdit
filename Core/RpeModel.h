#pragma once

#include "Beats.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace Ez::PhiEdit::Core
{
    using Color = std::array<double, 3>;
    using RgbaColor = std::array<double, 4>;
    using Point = std::array<double, 2>;
    using BezierPoints = std::array<double, 4>;
    using ShaderVector = std::variant<double, std::array<double,2>, std::array<double,3>, std::array<double,4>>;

    enum class NoteAbove : std::uint8_t { Below = 0, Above = 1 };
    enum class NoteFake : std::uint8_t { Real = 0, Fake = 1 };
    enum class NoteType : std::uint8_t { Tap = 1, Hold = 2, Flick = 3, Drag = 4 };
    enum class Bezier : std::uint8_t { Off = 0, On = 1 };
    enum class JudgeLineCover : std::uint8_t { Uncover = 0, Cover = 1 };

    // Numeric values intentionally match PhiEdit-2573's RPE enum.
    enum class EasingType : std::uint8_t
    {
        Linear = 1, OutSine, InSine, OutQuad, InQuad, IOSine, IOQuad,
        OutCubic, InCubic, OutQuart, InQuart, IOCubic, IOQuart,
        OutQuint, InQuint, OutExpo, InExpo, OutCirc, InCirc, OutBack, InBack,
        IOCirc, IOBack, OutElastic, InElastic, OutBounce, InBounce, IOBounce, IOElastic
    };

    struct ChartMeta final
    {
        std::string charter{"unknown"}, composer{"unknown"}, illustration{"unknown"};
        std::string level{"SP Lv.?"}, name{"unknown"};
        double offset{0.0};
        std::int32_t RPEVersion{100};
        bool is2573{true};
        std::optional<std::string> background, song;
    };

    struct TimeSegmentData
    {
        Beats startTime{ZeroBeats}, endTime{ZeroBeats};
        double cachedStartSeconds{0.0}, cachedEndSeconds{0.0};
        [[nodiscard]] double DurationBeats() const { return endTime.ToDouble() - startTime.ToDouble(); }
        void EnsureValid()
        {
            if (CompareBeats(startTime, endTime) > 0) std::swap(startTime, endTime);
            else if (CompareBeats(startTime, endTime) == 0) endTime = AddBeats(endTime, {0, 1, 1});
        }
        void CalculateSeconds(const std::vector<BPM>& bpms)
        {
            cachedStartSeconds = BeatsToSeconds(bpms, startTime);
            cachedEndSeconds = BeatsToSeconds(bpms, endTime);
        }
    };

    struct JudgementWindow final { std::array<double,2> perfect, good, bad; };
    struct JudgementRule final
    {
        JudgementWindow tap{{-0.08,0.08},{-0.16,0.16},{-0.18,0.18}};
        JudgementWindow hold{{-0.08,0.08},{-0.16,0.16},{-0.16,0.16}};
        JudgementWindow drag{{-0.18,0.18},{-0.18,0.18},{-0.18,0.18}};
        JudgementWindow flick{{-0.18,0.18},{-0.18,0.18},{-0.18,0.18}};
    };

    struct Note final : TimeSegmentData
    {
        NoteAbove above{NoteAbove::Above};
        double alpha{255.0};
        NoteType type{NoteType::Tap};
        NoteFake isFake{NoteFake::Real};
        double positionX{0.0}, size{1.0}, speed{1.0}, yOffset{0.0};
        double visibleTime{999999.0}, judgeArea{1.0};
        std::optional<Color> tint, tintHitEffects;
        std::optional<std::string> hitsound;
        std::string id;
        std::int32_t judgeLineNumber{0}, noteNumber{0};
        bool highlight{false}, cachedIsJudged{false}, missed{false}, holdJudged{false};
        double cachedPosX{0.0}, cachedPosY{0.0}, cachedDir{0.0};
        std::optional<double> hitSeconds, prejudgedSeconds;
        [[nodiscard]] const JudgementWindow& GetJudgementRange(const JudgementRule& rule = {}) const
        {
            switch (type) {
            case NoteType::Hold: return rule.hold;
            case NoteType::Drag: return rule.drag;
            case NoteType::Flick: return rule.flick;
            default: return rule.tap;
            }
        }
        [[nodiscard]] std::string GetJudgement(const JudgementRule& rule = {}) const
        {
            if (!hitSeconds) return "none";
            const double delta = cachedStartSeconds - *hitSeconds;
            const auto& w = GetJudgementRange(rule);
            if (delta >= w.perfect[0] && delta <= w.perfect[1]) return "perfect";
            if (delta >= w.good[0] && delta <= w.good[1]) return "good";
            if (delta >= w.bad[0] && delta <= w.bad[1]) return "bad";
            return "none";
        }
        std::string Hit(double seconds, const JudgementRule& rule = {})
        {
            if (isFake == NoteFake::Fake) return "FAKE";
            if (hitSeconds) return "ALREADY_HIT";
            hitSeconds = seconds;
            if (GetJudgement(rule) == "none") { hitSeconds.reset(); return "NOT_IN_JUDGEMENT_RANGE"; }
            return "SUCCESS";
        }
        void Unhit() noexcept { hitSeconds.reset(); }
    };

    template<class T>
    struct Event final : TimeSegmentData
    {
        Bezier bezier{Bezier::Off};
        BezierPoints bezierPoints{0.0,0.0,1.0,1.0};
        double easingLeft{0.0}, easingRight{1.0};
        EasingType easingType{EasingType::Linear};
        T start{}, end{};
        std::int32_t linkgroup{0};
        std::optional<Point> anchor;
        std::optional<double> transformStart, transformEnd;
        bool isDisabled{false};
        std::string id;
        std::int32_t judgeLineNumber{0}, eventNumber{0};
        std::string eventLayerId{"0"}, type;
        std::optional<double> cachedSpeedQZH;
    };
    using NumberEvent = Event<double>;
    using ColorEvent = Event<Color>;
    using TextEvent = Event<std::string>;

    struct EventLayer final
    {
        std::vector<NumberEvent> moveXEvents, moveYEvents, rotateEvents, alphaEvents, speedEvents;
        bool isSpeedQZHCacheValid{false};
        std::int32_t nextMoveX{0}, nextMoveY{0}, nextRotate{0}, nextAlpha{0}, nextSpeed{0};
    };
    struct ExtendedEventLayer final
    {
        std::vector<NumberEvent> scaleXEvents, scaleYEvents, paintEvents, inclineEvents;
        std::vector<ColorEvent> colorEvents;
        std::vector<TextEvent> textEvents;
    };

    struct AlphaControlPoint { EasingType easing{EasingType::Linear}; double alpha{1.0}, x{0.0}; };
    struct PosControlPoint { EasingType easing{EasingType::Linear}; double pos{1.0}, x{0.0}; };
    struct SizeControlPoint { EasingType easing{EasingType::Linear}; double size{1.0}, x{0.0}; };
    struct SkewControlPoint { EasingType easing{EasingType::Linear}; double skew{0.0}, x{0.0}; };
    struct YControlPoint { EasingType easing{EasingType::Linear}; double y{1.0}, x{0.0}; };

    struct JudgeLine final
    {
        std::int32_t Group{0};
        std::string Name{"Untitled"}, Texture{"line.png"};
        std::vector<EventLayer> eventLayers;
        ExtendedEventLayer extended;
        std::int32_t father{-1};
        JudgeLineCover isCover{JudgeLineCover::Cover};
        std::vector<Note> notes;
        std::int32_t zOrder{0};
        double bpmfactor{1.0};
        Point anchor{0.5,0.5};
        std::optional<std::string> attachUI;
        bool rotateWithFather{false};
        std::vector<AlphaControlPoint> alphaControl;
        std::vector<PosControlPoint> posControl;
        std::vector<SizeControlPoint> sizeControl;
        std::vector<SkewControlPoint> skewControl;
        std::vector<YControlPoint> yControl;
        std::int32_t id{0};
        [[nodiscard]] std::size_t numOfNotes() const noexcept { return notes.size(); }
        [[nodiscard]] std::size_t numOfEvents() const noexcept
        {
            std::size_t n = 0;
            for (const auto& l : eventLayers)
                n += l.moveXEvents.size()+l.moveYEvents.size()+l.rotateEvents.size()+l.alphaEvents.size()+l.speedEvents.size();
            return n + extended.scaleXEvents.size()+extended.scaleYEvents.size()+extended.colorEvents.size()+
                extended.paintEvents.size()+extended.textEvents.size();
        }
    };

    struct ActiveInterval final : TimeSegmentData { double readyFlash{0.5}; };
    struct BlockArea final
    {
        std::string Name{"噪域"};
        std::vector<ActiveInterval> activeIntervals;
        Beats appearTime{ZeroBeats}, disappearTime{ZeroBeats};
        Point bottomLeft{0.0,0.0}, topRight{0.0,0.0};
        double editorPositionX{0.0};
        bool isInvert{false};
        std::vector<NumberEvent> moveXEvents, moveYEvents, rotateEvents, scaleXEvents, scaleYEvents;
        std::int32_t index{0};
        double cachedAppearSeconds{0.0}, cachedDisappearSeconds{0.0};
    };

    struct ShaderEffect final
    {
        Beats start{ZeroBeats}, end{ZeroBeats};
        std::string shader{"chromatic"}, description;
        bool global{false}, isDisabled{false};
        std::vector<std::pair<std::string, ShaderVector>> vars;
        double cachedStartSeconds{0.0}, cachedEndSeconds{0.0};
    };
    struct Extra final
    {
        std::vector<BPM> bpm;
        std::vector<ShaderEffect> effects;
    };

    struct Chart final
    {
        std::vector<BPM> BPMList;
        ChartMeta META;
        std::vector<std::string> judgeLineGroup;
        std::vector<JudgeLine> judgeLineList;
        std::vector<BlockArea> blockAreaList;

        [[nodiscard]] std::vector<Note*> GetAllNotes()
        {
            std::vector<Note*> result;
            for (auto& line : judgeLineList) for (auto& note : line.notes) result.push_back(&note);
            std::stable_sort(result.begin(), result.end(), [](const Note* a, const Note* b) {
                return CompareBeats(a->startTime, b->startTime) < 0;
            });
            return result;
        }
        void CalculateSeconds()
        {
            BPMList = NormalizeBpmList(std::move(BPMList));
            for (auto& line : judgeLineList) {
                for (auto& note : line.notes) note.CalculateSeconds(BPMList);
                auto update = [&](auto& events) { for (auto& event : events) event.CalculateSeconds(BPMList); };
                for (auto& layer : line.eventLayers) {
                    update(layer.moveXEvents); update(layer.moveYEvents); update(layer.rotateEvents);
                    update(layer.alphaEvents); update(layer.speedEvents);
                    layer.isSpeedQZHCacheValid = false;
                }
                update(line.extended.scaleXEvents); update(line.extended.scaleYEvents);
                update(line.extended.colorEvents); update(line.extended.paintEvents);
                update(line.extended.textEvents); update(line.extended.inclineEvents);
            }
            for (auto& area : blockAreaList) {
                area.cachedAppearSeconds = BeatsToSeconds(BPMList, area.appearTime);
                area.cachedDisappearSeconds = BeatsToSeconds(BPMList, area.disappearTime);
                for (auto& interval : area.activeIntervals) interval.CalculateSeconds(BPMList);
                auto update = [&](auto& events) { for (auto& event : events) event.CalculateSeconds(BPMList); };
                update(area.moveXEvents); update(area.moveYEvents); update(area.rotateEvents);
                update(area.scaleXEvents); update(area.scaleYEvents);
            }
            for (auto& effect : Extra{}.effects) (void)effect;
        }
        [[nodiscard]] std::int32_t NextBlockAreaIndex() const noexcept
        {
            std::int32_t next = 0;
            for (const auto& area : blockAreaList) next = std::max(next, area.index + 1);
            return next;
        }
    };
}
