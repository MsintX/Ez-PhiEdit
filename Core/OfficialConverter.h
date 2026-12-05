#pragma once
// Official Phi chart -> RPE conversion ported from PhiEdit-2573/src/managers/main/convert.ts.
// Units, formatVersion handling, easing remapping and block-area jump metadata follow upstream.
#include "OfficialModel.h"
#include "RpeModel.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace Ez::PhiEdit::Core
{
    struct OfficialMetaSource final
    {
        std::string name, charter, composer, illustration, level;
    };
    struct OfficialConvertOptions final
    {
        std::string version{"0.1.0"};
        OfficialMetaSource meta;
    };
    struct OfficialConvertResult final
    {
        Chart chart;
        std::vector<std::string> errorMessages;
    };

    class OfficialConverter final
    {
        static constexpr double SecondsPerMinute=60.0;
        static constexpr double OfficialUnitsPerMinute=32.0;
        static constexpr double RpeWidth=1350.0, RpeHeight=900.0;
        static constexpr double SpeedScale=4.5;
        static constexpr double PositionXScale=75.9375;
        static constexpr double DefaultSpeed=SpeedScale;
        static constexpr double DefaultReadyFlash=0.5;

        struct Keyframe final
        {
            double seconds{0}, value{0};
            std::int32_t easeType{0};
            std::optional<Point> anchor;
        };

        static double Round(double value)
        {
            constexpr double factor=1000000.0;
            return std::round(value*factor)/factor;
        }
        static double SecondsPerUnit(double bpm)
        {
            return SecondsPerMinute/OfficialUnitsPerMinute/bpm;
        }
        static double ToRpeX(double x) { return x*RpeWidth-RpeWidth/2.0; }
        static double ToRpeY(double y) { return y*RpeHeight-RpeHeight/2.0; }
        static Beats ConvertTime(double time,double secondsPerUnit,double globalBpm)
        {
            return ToBeats(time*secondsPerUnit*globalBpm/SecondsPerMinute);
        }
        static NumberEvent CreateEvent(Beats startTime,Beats endTime,double start,double end,
            EasingType easing=EasingType::Linear,std::optional<Point> anchor=std::nullopt)
        {
            NumberEvent event;
            event.startTime=NormalizeBeats(startTime);event.endTime=NormalizeBeats(endTime);
            event.start=Round(start);event.end=Round(end);event.easingType=easing;
            event.bezier=Bezier::Off;event.bezierPoints={0,0,1,1};
            event.easingLeft=0;event.easingRight=1;event.linkgroup=0;event.isDisabled=false;
            event.anchor=anchor;
            return event;
        }
        static NoteType MapNoteType(std::int32_t type)
        {
            switch(static_cast<OfficialNoteType>(type)){
            case OfficialNoteType::Drag:return NoteType::Drag;
            case OfficialNoteType::Hold:return NoteType::Hold;
            case OfficialNoteType::Flick:return NoteType::Flick;
            default:return NoteType::Tap;
            }
        }
        static Note ConvertNote(OfficialNote const& source,NoteAbove above,double secondsPerUnit,double globalBpm,std::size_t line,std::size_t number)
        {
            Note note;
            note.above=above;note.alpha=255;note.startTime=ConvertTime(source.time,secondsPerUnit,globalBpm);
            note.endTime=ConvertTime(source.time+source.holdTime,secondsPerUnit,globalBpm);
            note.type=MapNoteType(source.type);
            note.speed=source.type==static_cast<int>(OfficialNoteType::Hold)?1.0:source.speed;
            note.isFake=NoteFake::Real;note.positionX=Round(source.positionX*PositionXScale);
            note.size=1;note.yOffset=0;note.visibleTime=999999;note.judgeArea=1;
            note.judgeLineNumber=static_cast<std::int32_t>(line);note.noteNumber=static_cast<std::int32_t>(number);
            return note;
        }
        static EasingType MapBlockAreaEasing(std::int32_t type,std::set<std::int32_t>& unknown)
        {
            switch(type){
            case 0:return EasingType::Linear;
            case 1:return EasingType::InQuad;
            case 2:return EasingType::OutQuad;
            case 3:return EasingType::IOQuad;
            case 4:return EasingType::InCubic;
            case 5:return EasingType::OutCubic;
            case 6:return EasingType::IOCubic;
            case 7:return EasingType::InQuart;
            case 8:return EasingType::OutQuart;
            case 9:return EasingType::IOQuart;
            case 10:return EasingType::InQuint;
            case 11:return EasingType::OutQuint;
            default:unknown.insert(type);return EasingType::Linear;
            }
        }
        static NumberEvent CreateKeyframeEvent(Beats startTime,Beats endTime,double start,double end,
            EasingType easing,std::optional<Point> anchor)
        {
            if(CompareBeats(startTime,endTime)>=0)return CreateEvent(endTime,endTime,end,end,easing,anchor);
            return CreateEvent(startTime,endTime,start,end,easing,anchor);
        }
        static void AttachJumpMetadata(NumberEvent& event,double from,double to,std::optional<Point> const& anchor)
        {
            if(anchor&&from!=to){event.transformStart=from;event.transformEnd=to;}
        }
        static std::vector<NumberEvent> CreateBlockAreaEvents(std::vector<Keyframe> keyframes,
            double globalBpm,std::set<std::int32_t>& unknown)
        {
            std::stable_sort(keyframes.begin(),keyframes.end(),[](auto const&a,auto const&b){return a.seconds<b.seconds;});
            std::vector<NumberEvent> events;
            if(keyframes.empty())return events;
            auto toTime=[&](double sec){return ToBeats(sec*globalBpm/SecondsPerMinute);};
            for(std::size_t i=0;i+1<keyframes.size();++i){
                auto const&current=keyframes[i];auto const&next=keyframes[i+1];
                auto startTime=toTime(current.seconds),endTime=toTime(next.seconds);
                if(current.easeType==13){
                    auto event=CreateKeyframeEvent(startTime,endTime,current.value,current.value,EasingType::Linear,current.anchor);
                    AttachJumpMetadata(event,current.value,next.value,current.anchor);events.push_back(std::move(event));
                }else if(current.easeType==14){
                    auto event=CreateKeyframeEvent(startTime,endTime,next.value,next.value,EasingType::Linear,current.anchor);
                    AttachJumpMetadata(event,current.value,next.value,current.anchor);events.push_back(std::move(event));
                }else if(current.easeType==12){
                    const double middleSeconds=current.seconds+(next.seconds-current.seconds)*0.5;
                    const double middleValue=current.value+(next.value-current.value)*0.5;
                    events.push_back(CreateKeyframeEvent(startTime,toTime(middleSeconds),current.value,middleValue,EasingType::InQuint,current.anchor));
                    events.push_back(CreateKeyframeEvent(toTime(middleSeconds),endTime,middleValue,next.value,EasingType::OutQuint,current.anchor));
                }else{
                    auto event=CreateKeyframeEvent(startTime,endTime,current.value,next.value,MapBlockAreaEasing(current.easeType,unknown),current.anchor);
                    if(CompareBeats(startTime,endTime)==0)AttachJumpMetadata(event,current.value,next.value,current.anchor);
                    events.push_back(std::move(event));
                }
            }
            auto const&last=keyframes.back();auto lastTime=toTime(last.seconds);
            events.push_back(CreateKeyframeEvent(lastTime,lastTime,last.value,last.value,EasingType::Linear,last.anchor));
            return events;
        }
        static JudgeLine ConvertJudgeLine(OfficialJudgeLine const& source,double globalBpm,std::int32_t formatVersion,
            std::vector<std::string>& errors,std::size_t lineIndex)
        {
            const double secondsPerUnit=SecondsPerUnit(source.bpm);
            auto timeToBeats=[&](double time){return ConvertTime(time,secondsPerUnit,globalBpm);};
            EventLayer layer;
            for(auto const&event:source.speedEvents){
                if(event.startTime>event.endTime)continue;
                layer.speedEvents.push_back(CreateEvent(timeToBeats(event.startTime),timeToBeats(event.endTime),
                    Round(event.value*SpeedScale),Round(event.value*SpeedScale)));
            }
            if(layer.speedEvents.empty()){
                errors.push_back("第"+std::to_string(lineIndex)+"号判定线：官方谱面缺少速度事件，已补充默认速度事件。");
                layer.speedEvents.push_back(CreateEvent(ZeroBeats,ZeroBeats,DefaultSpeed,DefaultSpeed));
            }
            for(auto const&event:source.judgeLineMoveEvents){
                if(event.startTime>event.endTime)continue;
                double sx,sy,ex,ey;
                if(formatVersion==1){
                    sx=(event.start-std::fmod(event.start,1000.0))/1000.0;sy=std::fmod(event.start,1000.0);
                    ex=(event.end-std::fmod(event.end,1000.0))/1000.0;ey=std::fmod(event.end,1000.0);
                    sx=sx*RpeWidth/880.0-RpeWidth/2.0;ex=ex*RpeWidth/880.0-RpeWidth/2.0;
                    sy=sy*RpeHeight/520.0-RpeHeight/2.0;ey=ey*RpeHeight/520.0-RpeHeight/2.0;
                }else{
                    sx=event.start*RpeWidth-RpeWidth/2.0;ex=event.end*RpeWidth-RpeWidth/2.0;
                    sy=event.start2*RpeHeight-RpeHeight/2.0;ey=event.end2*RpeHeight-RpeHeight/2.0;
                }
                layer.moveXEvents.push_back(CreateEvent(timeToBeats(event.startTime),timeToBeats(event.endTime),sx,ex));
                layer.moveYEvents.push_back(CreateEvent(timeToBeats(event.startTime),timeToBeats(event.endTime),sy,ey));
            }
            for(auto const&event:source.judgeLineRotateEvents)
                if(event.startTime<=event.endTime)layer.rotateEvents.push_back(CreateEvent(timeToBeats(event.startTime),timeToBeats(event.endTime),-event.start,-event.end));
            for(auto const&event:source.judgeLineDisappearEvents)
                if(event.startTime<=event.endTime)layer.alphaEvents.push_back(CreateEvent(timeToBeats(event.startTime),timeToBeats(event.endTime),event.start*255.0,event.end*255.0));

            JudgeLine line;
            line.Group=0;line.Name="Untitled";line.Texture="line.png";line.father=-1;line.rotateWithFather=false;
            line.isCover=JudgeLineCover::Cover;line.zOrder=0;line.anchor={0.5,0.5};line.bpmfactor=1;
            line.alphaControl={{EasingType::Linear,1,0},{EasingType::Linear,1,999999}};
            line.posControl={{EasingType::Linear,1,0},{EasingType::Linear,1,999999}};
            line.sizeControl={{EasingType::Linear,1,0},{EasingType::Linear,1,999999}};
            line.skewControl={{EasingType::Linear,1,0},{EasingType::Linear,1,999999}};
            line.yControl={{EasingType::Linear,1,0},{EasingType::Linear,1,999999}};
            line.eventLayers.push_back(std::move(layer));
            for(auto const&note:source.notesAbove)line.notes.push_back(ConvertNote(note,NoteAbove::Above,secondsPerUnit,globalBpm,lineIndex,line.notes.size()));
            for(auto const&note:source.notesBelow)line.notes.push_back(ConvertNote(note,NoteAbove::Below,secondsPerUnit,globalBpm,lineIndex,line.notes.size()));
            std::stable_sort(line.notes.begin(),line.notes.end(),[](auto const&a,auto const&b){return CompareBeats(a.startTime,b.startTime)<0;});
            for(std::size_t i=0;i<line.notes.size();++i)line.notes[i].noteNumber=static_cast<std::int32_t>(i);
            return line;
        }
        static BlockArea ConvertBlockArea(OfficialBlockArea const& source,double globalBpm,std::size_t index,std::set<std::int32_t>& unknown)
        {
            auto toTime=[&](double sec){return ToBeats(sec*globalBpm/SecondsPerMinute);};
            auto toX=[](double x){return Round(x*RpeWidth-RpeWidth/2.0);};
            auto toY=[](double y){return Round(y*RpeHeight-RpeHeight/2.0);};
            BlockArea area;area.Name="噪域"+std::to_string(index+1);
            area.bottomLeft={toX(source.bottomLeftPercentage[0]),toY(source.bottomLeftPercentage[1])};
            area.topRight={toX(source.topRightPercentage[0]),toY(source.topRightPercentage[1])};
            area.appearTime=toTime(source.appearTime);area.disappearTime=toTime(source.disappearTime);
            area.isInvert=source.isSubtract;area.index=static_cast<std::int32_t>(index);
            ActiveInterval interval;interval.startTime=toTime(source.enableTime);interval.endTime=toTime(source.disableTime);interval.readyFlash=DefaultReadyFlash;
            area.activeIntervals.push_back(interval);

            std::vector<Keyframe> moveX,moveY,scaleX,scaleY,rotate;
            for(auto const&e:source.moveEvents){
                moveX.push_back({e.time,toX(e.endPosition[0]),e.easeTypeX,std::nullopt});
                moveY.push_back({e.time,toY(e.endPosition[1]),e.easeTypeY,std::nullopt});
            }
            for(auto const&e:source.scaleEvents){
                Point anchor{toX(e.anchor[0]),toY(e.anchor[1])};
                scaleX.push_back({e.time,e.scale[0],e.easeTypeX,anchor});
                scaleY.push_back({e.time,e.scale[1],e.easeTypeY,anchor});
            }
            for(auto const&e:source.rotateEvents){
                Point anchor{toX(e.anchor[0]),toY(e.anchor[1])};
                rotate.push_back({e.time,-e.rotation,e.easeType,anchor});
            }
            area.moveXEvents=CreateBlockAreaEvents(std::move(moveX),globalBpm,unknown);
            area.moveYEvents=CreateBlockAreaEvents(std::move(moveY),globalBpm,unknown);
            area.scaleXEvents=CreateBlockAreaEvents(std::move(scaleX),globalBpm,unknown);
            area.scaleYEvents=CreateBlockAreaEvents(std::move(scaleY),globalBpm,unknown);
            area.rotateEvents=CreateBlockAreaEvents(std::move(rotate),globalBpm,unknown);
            return area;
        }

        static double PickGlobalBpm(OfficialChart const& chart)
        {
            double result=120;std::size_t maximum=0;
            for(auto const&line:chart.judgeLineList){
                std::size_t count=0;for(auto const&other:chart.judgeLineList)if(other.bpm==line.bpm)++count;
                if(count>maximum){maximum=count;result=line.bpm;}
            }
            return result;
        }
        static std::int32_t ParseVersion(std::string const&version)
        {
            std::string digits;for(char c:version)if(c>='0'&&c<='9')digits.push_back(c);
            if(digits.empty())return 100;
            try{return static_cast<std::int32_t>(std::stoi(digits));}catch(...){return 100;}
        }

    public:
        [[nodiscard]] static OfficialConvertResult Convert(OfficialChart const& official,OfficialConvertOptions const& options={})
        {
            OfficialConvertResult result;
            const double globalBpm=PickGlobalBpm(official);
            std::int32_t formatVersion=official.formatVersion;
            if(formatVersion!=1&&formatVersion!=3){result.errorMessages.push_back("不支持的官方 formatVersion："+std::to_string(formatVersion)+"，已按 3 解析移动事件。");formatVersion=3;}
            if(official.judgeLineList.empty())result.errorMessages.push_back("官方谱面中没有任何判定线，转换后的谱面将没有判定线。");
            result.chart.BPMList={{globalBpm,ZeroBeats}};
            result.chart.META.name=options.meta.name.empty()?"unknown":options.meta.name;
            result.chart.META.charter=options.meta.charter.empty()?"unknown":options.meta.charter;
            result.chart.META.composer=options.meta.composer.empty()?"unknown":options.meta.composer;
            result.chart.META.illustration=options.meta.illustration.empty()?"unknown":options.meta.illustration;
            result.chart.META.level=options.meta.level.empty()?"SP Lv.?":options.meta.level;
            result.chart.META.offset=Round(official.offset*1000.0);
            result.chart.META.RPEVersion=ParseVersion(options.version);
            result.chart.META.is2573=true;
            result.chart.judgeLineGroup.clear();
            for(std::size_t i=0;i<official.judgeLineList.size();++i)
                result.chart.judgeLineList.push_back(ConvertJudgeLine(official.judgeLineList[i],globalBpm,formatVersion,result.errorMessages,i));
            std::set<std::int32_t> unknown;
            for(std::size_t i=0;i<official.blockAreaList.size();++i)
                result.chart.blockAreaList.push_back(ConvertBlockArea(official.blockAreaList[i],globalBpm,i,unknown));
            if(!unknown.empty()){
                std::string values;for(auto value:unknown){if(!values.empty())values+="、";values+=std::to_string(value);}
                result.errorMessages.push_back("噪域中出现了未知的缓动编号："+values+"。这些缓动将会退化为线性缓动。");
            }
            result.chart.CalculateSeconds();
            return result;
        }
    };
}
