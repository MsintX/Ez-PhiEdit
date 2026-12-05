#include "Core/Easing.h"
#include "Core/Judgement.h"
#include "Core/Math.h"
#include "Core/Color.h"
#include "Core/Algorithm.h"
#include "Core/History.h"
#include "Core/EventEmitter.h"
#include "Core/OfficialModel.h"
#include "Core/OfficialConverter.h"
#include "Core/BlockAreaGeometry.h"
#include "Core/PolygonBoolean.h"
#include "Core/Validation.h"
#include "Core/Selection.h"
#include "Core/EventEvaluation.h"
#include "Core/ExpressionCalculator.h"
#include "Core/ChartRuntime.h"
#include "Core/ShaderCatalog.h"
#include "Core/ChartEditing.h"
#include <cassert>
#include <cmath>
#include <vector>
using namespace Ez::PhiEdit::Core;
int main(){
 const Beats half{4,1,2}; assert(std::abs(half.ToDouble()-4.5)<1e-9);
 assert(std::abs(NormalizeBeats({4,2,4}).ToDouble()-4.5)<1e-9);
 assert(std::abs(AddBeats({2,1,2},{1,1,2}).ToDouble()-4.0)<1e-9);
 assert(CompareBeats({3,0,1},{2,2,2})==0);
 assert(std::abs(ParseBeats("4:1/2").ToDouble()-4.5)<1e-9);
 const std::vector<BPM> bpms{{120.0,{0,0,1}},{60.0,{4,0,1}}};
 assert(std::abs(BeatsToSeconds(bpms,{4,1,2})-2.5)<1e-9);
 assert(std::abs(SecondsToBeats(bpms,2.5)-4.5)<1e-9);
 assert(std::abs(EvaluateEasing(EasingType::Linear,0.0))<1e-9);
 assert(std::abs(EvaluateEasing(EasingType::Linear,1.0)-1.0)<1e-9);
 assert(std::abs(CubicBezierEase({0,0,1,1},.5)-.5)<1e-4);
 assert(std::abs(Math::Distance(0,0,3,4)-5)<1e-9);
 assert(ParseRGBColor("#ff0080").has_value());
 assert(ColorToHex({255,0,128})=="#ff0080");
 std::vector<int> values{1,3}; InsertSorted(values,2,[](int a,int b){return a<b;}); assert(values[1]==2);
 History history; int n=0; history.Push({"increment",[&]{--n;},[&]{++n;}}); assert(history.Undo()&&n==-1); assert(history.Redo()&&n==0);
 EventEmitter<int> emitter; int observed=0; emitter.On(1,[&](int v){observed=v;}); emitter.Emit(1,42); assert(observed==42);
 Polygon p=TransformBlockAreaRectangle({0,0},{2,2},{1,1},{1,1},0); assert(PointInPolygon(p,{1,1}));
 Polygon q=TransformBlockAreaRectangle({1,1},{3,3},{2,2},{1,1},0); assert(PolygonsIntersect(p,q));
 auto clipped=IntersectConvexPolygons(p,q); assert(clipped.points.size()>=3);
 Polygon a{{{0,0},{4,0},{4,4},{0,4}}},b{{{2,2},{6,2},{6,6},{2,6}}};
 auto booleanIntersection=PolygonBoolean::Intersect({a},{b});assert(booleanIntersection.size()==1);assert(std::abs(PolygonArea(booleanIntersection[0])-4.0)<1e-6);
 auto booleanDifference=PolygonBoolean::Difference({a},{b});assert(booleanDifference.size()==1);assert(std::abs(PolygonArea(booleanDifference[0])-12.0)<1e-6);
 auto booleanUnion=PolygonBoolean::Union({a,b});double unionArea=0;for(auto const&v:booleanUnion)unionArea+=PolygonArea(v);assert(std::abs(unionArea-28.0)<1e-6);
 assert(std::abs(PolygonArea(clipped)-1.0)<1e-9);
 std::array<Math::Point,4> quad{{{0,2},{2,2},{2,0},{0,0}}};
 assert(IsPointInConvexQuad({1,1},quad)); assert(!IsPointInConvexQuad({3,1},quad));
 BlockAreaGeometryEvent scaleEvent; scaleEvent.cachedStartSeconds=0; scaleEvent.start=1; scaleEvent.end=2;
 scaleEvent.sampler=[](double){return 2.0;};
 std::vector<BlockAreaGeometryEvent> sx{scaleEvent}, empty;
 // Missing anchor defaults to the block area's own center.
 auto centeredCorners=GetBlockAreaCorners(1,{1,0},{1,1},{1,0},0,{1,1},sx,empty,empty);
 assert(std::abs(centeredCorners[1].x-2.0)<1e-9);
 // An explicit origin anchor moves the center trajectory from x=1 to x=2.
 sx.front().hasAnchor=true;
 sx.front().anchor={0,0};
 auto anchoredCorners=GetBlockAreaCorners(1,{1,0},{1,1},{1,0},0,{1,1},sx,empty,empty);
 assert(std::abs(anchoredCorners[1].x-3.0)<1e-9);
 assert(IsValidBpm(120));
 ExpressionCalculator calculator({{"x",2.0}}); assert(std::abs(calculator.Calculate("sin(pi/2)+x^2")-5.0)<1e-9);
 Event<double> ev; ev.start=0; ev.end=10; ev.cachedStartSeconds=0; ev.cachedEndSeconds=2; assert(std::abs(InterpolateNumberEventValue(ev,1)-5.0)<1e-9);
 JudgementEngine judge;judge.Reset({JudgementNote{1,1.0,1.0,false}});assert(judge.HitNearest(1.0)==JudgementGrade::Perfect);assert(judge.Stats().perfect==1);
 JudgementEngine holdJudge;holdJudge.Reset({JudgementNote{2,1.0,3.0,false}});assert(holdJudge.HitNearest(1.0)==JudgementGrade::Perfect);holdJudge.Tick(2.7);assert(holdJudge.Stats().perfect==0);holdJudge.Tick(2.78);assert(holdJudge.Stats().perfect==1);
 OfficialChart official; official.BPMList.push_back({120,0}); assert(official.BPMList.size()==1);
 Chart editChart; editChart.BPMList=bpms; editChart.judgeLineList.emplace_back(); editChart.judgeLineList.front().eventLayers.emplace_back();
 Event<double> editEvent; editEvent.start=0;editEvent.end=1;editEvent.startTime=ToBeats(0);editEvent.endTime=ToBeats(2);
 editChart.judgeLineList.front().eventLayers.front().moveXEvents.push_back(editEvent);
 editChart.judgeLineList.front().extended.scaleXEvents.push_back(editEvent);
 assert(SetSelectedEventsDisabled(editChart,{{0,0,0,EventTrack::MoveX},{0,0,0,EventTrack::ScaleX}},true)==2);
 assert(editChart.judgeLineList.front().eventLayers.front().moveXEvents.front().isDisabled);
 assert(ShiftSelectedEvents(editChart,{{0,0,0,EventTrack::MoveX}},1)==1);
 assert(std::abs(editChart.judgeLineList.front().eventLayers.front().moveXEvents.front().startTime.ToDouble()-1)<1e-9);
 assert(DeleteSelectedEvents(editChart,{{0,0,0,EventTrack::ScaleX}})==1);
 Note duplicateNote; duplicateNote.judgeLineNumber=0;duplicateNote.startTime=ToBeats(1);duplicateNote.endTime=ToBeats(1);
 editChart.judgeLineList.front().notes.push_back(duplicateNote);
 auto duplicated=DuplicateNotes(editChart,{{0,0}},2,5);assert(duplicated.size()==1);
 assert(std::abs(editChart.judgeLineList.front().notes[duplicated.front().note].positionX-5)<1e-9);

 OfficialChart officialSource; officialSource.formatVersion=3; officialSource.offset=0.25;
 OfficialJudgeLine officialLine; officialLine.bpm=120;
 officialLine.speedEvents.push_back({0,64,1,0});
 OfficialNote officialHold; officialHold.type=3; officialHold.time=32; officialHold.holdTime=16; officialHold.positionX=1; officialHold.speed=2;
 officialLine.notesAbove.push_back(officialHold);
 officialLine.judgeLineMoveEvents.push_back({0,32,0.5,0.75,0.5,0.25});
 officialLine.judgeLineRotateEvents.push_back({0,32,10,20});
 officialLine.judgeLineDisappearEvents.push_back({0,32,1,0.5});
 officialSource.judgeLineList.push_back(officialLine);
 OfficialBlockArea officialArea; officialArea.bottomLeftPercentage={0.1,0.2}; officialArea.topRightPercentage={0.9,0.8};
 officialArea.appearTime=0; officialArea.enableTime=0.1; officialArea.disableTime=1.5; officialArea.disappearTime=2; officialArea.isSubtract=true;
 officialArea.moveEvents.push_back({{0.5,0.5},0,0,0}); officialArea.moveEvents.push_back({{0.75,0.75},1,0,0});
 officialArea.scaleEvents.push_back({{0.5,0.5},0,13,13,{1,1}}); officialArea.scaleEvents.push_back({{0.5,0.5},1,0,0,{2,2}}); officialArea.scaleEvents.push_back({{0.5,0.5},2,0,0,{3,3}});
 officialArea.rotateEvents.push_back({{0.5,0.5},0,0,0}); officialArea.rotateEvents.push_back({{0.5,0.5},1,0,90});
 officialSource.blockAreaList.push_back(officialArea);
 OfficialConvertOptions convertOptions; convertOptions.version="0.2.2"; convertOptions.meta.name="Converted";
 auto converted=OfficialConverter::Convert(officialSource,convertOptions);
 assert(converted.chart.META.name=="Converted"); assert(converted.chart.META.offset==250); assert(converted.chart.META.RPEVersion==22);
 assert(converted.chart.BPMList.size()==1&&converted.chart.BPMList.front().bpm==120);
 assert(converted.chart.judgeLineList.size()==1); auto const&convertedLine=converted.chart.judgeLineList.front();
 assert(convertedLine.notes.size()==1); assert(convertedLine.notes.front().type==NoteType::Hold);
 assert(std::abs(convertedLine.notes.front().startTime.ToDouble()-1.0)<1e-9);
 assert(std::abs(convertedLine.notes.front().endTime.ToDouble()-1.5)<1e-9);
 assert(convertedLine.notes.front().speed==1.0); assert(std::abs(convertedLine.notes.front().positionX-75.9375)<1e-6);
 assert(std::abs(convertedLine.eventLayers.front().speedEvents.front().end-4.5)<1e-9);
 assert(std::abs(convertedLine.eventLayers.front().moveXEvents.front().end-337.5)<1e-9);
 assert(std::abs(convertedLine.eventLayers.front().moveYEvents.front().end+225.0)<1e-9);
 assert(convertedLine.eventLayers.front().rotateEvents.front().end==-20);
 assert(convertedLine.eventLayers.front().alphaEvents.front().start==255);
 assert(converted.chart.blockAreaList.size()==1); auto const&convertedArea=converted.chart.blockAreaList.front();
 assert(convertedArea.isInvert); assert(convertedArea.activeIntervals.size()==1);
 assert(convertedArea.moveXEvents.size()==2); assert(convertedArea.scaleXEvents.size()==3);
 assert(convertedArea.scaleXEvents.front().transformStart.has_value());
 assert(convertedArea.scaleXEvents.front().transformEnd.has_value());

 Note note; note.cachedStartSeconds=10; assert(note.Hit(10)=="SUCCESS"); assert(note.GetJudgement()=="perfect");
 auto shader=CreateDefaultShaderEffect("chromatic",{0,0,1},{4,0,1}); assert(shader.vars.size()==2);
 assert(IsShaderVariableValid("vignette","color")); assert(!IsShaderVariableValid("vignette","unknown"));
 Event<double> speed; speed.start=10; speed.end=10; speed.cachedStartSeconds=0; speed.cachedEndSeconds=10;
 EventLayer layer; layer.speedEvents.push_back(speed); assert(std::abs(IntegrateLayerSpeed(layer,0,1)-1200.0)<1e-6);
 Chart renderChart; renderChart.BPMList=bpms; renderChart.judgeLineList.emplace_back();
 renderChart.judgeLineList.front().eventLayers.emplace_back();
 renderChart.judgeLineList.front().eventLayers.front().moveXEvents.push_back(ev);
 renderChart.judgeLineList.front().notes.push_back(note); renderChart.CalculateSeconds();
 auto frame=ChartRuntime::BuildFrame(renderChart,1.0); assert(frame.judgeLines.size()==1); assert(frame.notes.size()==1);
 auto fillCount=FillNotes(renderChart,0,renderChart.judgeLineList.front().notes.front(),2,3,0.5); assert(fillCount==3);
 assert(renderChart.judgeLineList.front().notes.size()==4);
 auto deleted=DeleteNotes(renderChart,{{0,1},{0,2}}); assert(deleted==2); assert(renderChart.judgeLineList.front().notes.size()==2);
 Chart chart; chart.BPMList=bpms; chart.judgeLineList.emplace_back(); chart.judgeLineList.front().notes.push_back(note); chart.CalculateSeconds();
 return 0;
}