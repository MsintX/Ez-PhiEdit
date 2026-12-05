#pragma once

#include "Beats.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace Ez::PhiEdit::Core
{
    using Color = std::array<double, 3>;
    using BezierPoints = std::array<double, 4>;
    using EventValue = std::variant<double, Color, std::string>;

    enum class NoteType : std::uint8_t { Tap = 1, Hold = 2, Flick = 3, Drag = 4 };
    enum class NoteSide : std::uint8_t { Below = 0, Above = 1 };
    enum class EasingType : std::uint8_t
    {
        Linear = 1, OutSine, InSine, OutQuad, InQuad, InOutSine, InOutQuad,
        OutCubic, InCubic, OutQuart, InQuart, InOutCubic, InOutQuart,
        OutQuint, InQuint, OutExpo, InExpo, OutCirc, InCirc, OutBack,
        InBack, InOutCirc, InOutBack, OutElastic, InElastic, OutBounce,
        InBounce, InOutBounce, InOutElastic
    };

    struct Bpm final { double value{ 120.0 }; Beats startTime{}; };

    struct ChartMeta final
    {
        std::string name{ "unknown" }, level{ "SP Lv.?" }, charter{ "unknown" };
        std::string composer{ "unknown" }, illustration{ "unknown" };
        double offsetMilliseconds{ 0.0 };
        std::int32_t rpeVersion{ 100 };
        std::optional<std::string> background, song;
    };

    struct Note final
    {
        NoteType type{ NoteType::Tap };
        Beats startTime{}, endTime{};
        NoteSide side{ NoteSide::Above };
        double alpha{ 255.0 }, positionX{ 0.0 }, size{ 1.0 }, speed{ 1.0 };
        double yOffset{ 0.0 }, visibleTime{ 999999.0 }, judgeArea{ 1.0 };
        bool isFake{ false };
        std::optional<Color> tint, tintHitEffects;
        std::optional<std::string> hitsound;
    };

    struct Event final
    {
        Beats startTime{}, endTime{};
        EventValue start{ 0.0 }, end{ 0.0 };
        bool bezier{ false };
        BezierPoints bezierPoints{ 0.0, 0.0, 1.0, 1.0 };
        double easingLeft{ 0.0 }, easingRight{ 1.0 };
        EasingType easingType{ EasingType::Linear };
        std::int32_t linkgroup{ 0 };
        std::optional<std::array<double, 2>> anchor;
        bool isDisabled{ false };
    };

    struct EventLayer final
    {
        std::vector<Event> moveX, moveY, rotate, alpha, speed;
    };

    struct ExtendedEventLayer final
    {
        std::vector<Event> scaleX, scaleY, color, paint, text, incline;
    };

    struct JudgeLineControlPoint final
    {
        double x{ 0.0 }, value{ 1.0 };
        EasingType easing{ EasingType::Linear };
    };

    struct JudgeLine final
    {
        std::int32_t group{ 0 };
        std::string name{ "Untitled" }, texture{ "line.png" };
        std::int32_t father{ -1 }, zOrder{ 0 };
        double bpmFactor{ 1.0 };
        std::array<double, 2> anchor{ 0.5, 0.5 };
        bool isCover{ true }, rotateWithFather{ false };
        std::optional<std::string> attachUI;
        std::vector<EventLayer> eventLayers;
        ExtendedEventLayer extended;
        std::vector<Note> notes;

        // Preserve RPE control tracks even though their runtime behavior is not implemented yet.
        std::vector<JudgeLineControlPoint> alphaControl, posControl, sizeControl, skewControl, yControl;
    };

    struct Chart final
    {
        std::vector<Bpm> bpmList;
        ChartMeta meta;
        std::vector<std::string> judgeLineGroup;
        std::vector<JudgeLine> judgeLineList;
    };
}
