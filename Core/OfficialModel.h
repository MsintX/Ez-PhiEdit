#pragma once
// Phigros Official chart data model. Ported from PhiEdit-2573/src/models/official.
#include "Color.h"
#include "Math.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Ez::PhiEdit::Core
{
    enum class OfficialNoteType : std::int32_t { Tap=1, Drag=2, Hold=3, Flick=4 };
    struct OfficialNote final
    {
        std::int32_t type{1};
        double time{0}, holdTime{0}, positionX{0}, speed{1}, floorPosition{0};
    };
    struct OfficialBpm final { double bpm{120}, startTime{0}; };
    struct OfficialEvent final
    {
        double startTime{0}, endTime{0}, start{0}, end{0}, start2{0}, end2{0};
    };
    struct OfficialSpeedEvent final
    {
        double startTime{0}, endTime{0}, value{0}, floorPosition{0};
    };
    struct OfficialBlockAreaMoveEvent final
    {
        std::array<double,2> endPosition{0,0};
        double time{0};
        std::int32_t easeTypeX{0}, easeTypeY{0};
    };
    struct OfficialBlockAreaRotateEvent final
    {
        std::array<double,2> anchor{0,0};
        double time{0};
        std::int32_t easeType{0};
        double rotation{0};
    };
    struct OfficialBlockAreaScaleEvent final
    {
        std::array<double,2> anchor{0,0};
        double time{0};
        std::int32_t easeTypeX{0}, easeTypeY{0};
        std::array<double,2> scale{1,1};
    };
    struct OfficialBlockArea final
    {
        std::array<double,2> topRightPercentage{1,1}, bottomLeftPercentage{0,0};
        double appearTime{0}, enableTime{0}, disableTime{0}, disappearTime{0};
        bool isSubtract{false};
        std::vector<OfficialBlockAreaRotateEvent> rotateEvents;
        std::vector<OfficialBlockAreaMoveEvent> moveEvents;
        std::vector<OfficialBlockAreaScaleEvent> scaleEvents;
    };
    struct OfficialJudgeLine final
    {
        double bpm{120};
        std::vector<OfficialNote> notesAbove, notesBelow;
        std::vector<OfficialSpeedEvent> speedEvents;
        std::vector<OfficialEvent> judgeLineMoveEvents, judgeLineRotateEvents, judgeLineDisappearEvents;
        // Compatibility aliases retained for earlier internal prototypes.
        std::vector<OfficialEvent> moveEvents, rotateEvents, disappearEvents;
    };
    struct OfficialChart final
    {
        std::int32_t formatVersion{3};
        double offset{0};
        std::vector<OfficialBpm> BPMList;
        std::vector<OfficialJudgeLine> judgeLineList;
        std::vector<OfficialBlockArea> blockAreaList;
    };
}
