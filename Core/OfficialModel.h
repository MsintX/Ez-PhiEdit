#pragma once
#include "Color.h"
#include "Math.h"
#include <array>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace Ez::PhiEdit::Core
{
enum class OfficialNoteType:int{Tap=1,Drag=2,Hold=3,Flick=4};
struct OfficialNote{int type{1};double time{0},holdTime{0},positionX{0},speed{1},floorPosition{0};};
struct OfficialBpm{double bpm{120},startTime{0};};
struct OfficialEvent{double startTime{0},endTime{0},start{0},end{0};};
struct OfficialBlockAreaMoveEvent{std::array<double,2> endPosition{};double time{0};int easeTypeX{0},easeTypeY{0};};
struct OfficialBlockAreaRotateEvent{std::array<double,2> anchor{};double time{0};int easeType{0};double rotation{0};};
struct OfficialBlockAreaScaleEvent{std::array<double,2> anchor{};double time{0};int easeTypeX{0},easeTypeY{0};std::array<double,2> scale{1,1};};
struct OfficialBlockArea{std::array<double,2> topRightPercentage{1,1},bottomLeftPercentage{0,0};double appearTime{0},enableTime{0},disableTime{0},disappearTime{0};bool isSubtract{false};std::vector<OfficialBlockAreaRotateEvent> rotateEvents;std::vector<OfficialBlockAreaMoveEvent> moveEvents;std::vector<OfficialBlockAreaScaleEvent> scaleEvents;};
struct OfficialJudgeLine{std::vector<OfficialNote> notesAbove,notesBelow;std::vector<OfficialEvent> speedEvents,moveEvents,rotateEvents,disappearEvents;};
struct OfficialChart{std::vector<OfficialBpm> BPMList;std::vector<OfficialJudgeLine> judgeLineList;std::vector<OfficialBlockArea> blockAreaList;};
}
