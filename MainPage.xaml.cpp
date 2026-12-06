#include "pch.h"
#include "MainPage.xaml.h"
#include "Core/ChartRuntime.h"
#include "Core/Easing.h"
#include "Core/JudgeLineTransform.h"
#include "Core/ZipPackage.h"
#include "Core/EditorOperations.h"
#include <winrt/Windows.System.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Media.Core.h>
#include <winrt/Windows.Media.Playback.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.Media.Imaging.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <limits>
#include <cstdlib>
#include <cwchar>

using namespace winrt;
using namespace Windows::Data::Json;
using namespace Windows::Storage;
using namespace Windows::Storage::Pickers;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Xaml::Media;
using namespace Windows::UI::Xaml::Shapes;

namespace
{
    hstring ReadString(JsonObject const& object, wchar_t const* key, wchar_t const* fallback)
    {
        if (!object || !object.HasKey(key)) return hstring{fallback};
        auto value=object.GetNamedValue(key);
        return value.ValueType()==JsonValueType::String ? value.GetString() : hstring{fallback};
    }
    hstring Count(JsonObject const& object, wchar_t const* key)
    {
        if (!object || !object.HasKey(key)) return L"0";
        auto value=object.GetNamedValue(key);
        return value.ValueType()==JsonValueType::Array ? to_hstring(value.GetArray().Size()) : L"0";
    }
    hstring FormatTime(double seconds)
    {
        if (!std::isfinite(seconds) || seconds<0) seconds=0;
        auto ms=static_cast<std::int64_t>(seconds*1000.0);
        auto minutes=ms/60000, secs=(ms/1000)%60, milli=ms%1000;
        wchar_t buffer[32]{};
        swprintf_s(buffer,L"%02lld:%02lld.%03lld",static_cast<long long>(minutes),static_cast<long long>(secs),static_cast<long long>(milli));
        return buffer;
    }
}

namespace winrt::Ez::PhiEdit::implementation
{
    std::int32_t MainPage::SelectedNoteCount() const
    {
        return static_cast<std::int32_t>(m_multiSelection.Items().size());
    }

    MainPage::MainPage()
    {
        InitializeComponent();
        m_playbackTimer=DispatcherTimer();
        m_playbackTimer.Interval(std::chrono::milliseconds(33));
        m_playbackTimer.Tick([this](auto const&,auto const&){ UpdatePlaybackPosition(); });
    }

    void MainPage::SetStatus(hstring const& title,hstring const& message,Microsoft::UI::Xaml::Controls::InfoBarSeverity severity)
    {
        ChartInfoBar().Title(title); ChartInfoBar().Message(message);
        ChartInfoBar().Severity(severity); ChartInfoBar().IsOpen(true);
    }

    void MainPage::SetDocument(::Ez::PhiEdit::Uwp::ChartDocument const& document)
    {
        m_document=document; m_selectedLine=-1; m_selectedNote=-1;
        m_modelErrors.clear();
        m_coreChart=::Ez::PhiEdit::Uwp::RpeModelParser::Parse(m_document.root,m_modelErrors);
        m_history.clear(); m_history.push_back(m_document.Serialize()); m_historyIndex=0;
        SaveButton().IsEnabled(true);
        UpdateSummary(); RenderChart();
    }

    void MainPage::UpdateSummary()
    {
        auto root=m_document.root;
        JsonObject meta{nullptr};
        if(root.HasKey(L"META")&&root.GetNamedValue(L"META").ValueType()==JsonValueType::Object) meta=root.GetNamedObject(L"META");
        ChartNameText().Text(ReadString(meta,L"name",L"unknown"));
        BpmSummary().Text(L"BPM："+Count(root,L"BPMList"));
        LineSummary().Text(L"判定线："+to_hstring(m_document.LineCount()));
        NoteSummary().Text(L"音符："+to_hstring(m_document.NoteCount()));
        std::vector<::Ez::PhiEdit::Core::JudgementNote> judgeNotes;
        auto allLines=m_document.Lines();
        ::Ez::PhiEdit::Core::JudgeLineTransform judgeTransform;judgeTransform.SetBpm(m_document.root.GetNamedArray(L"BPMList"));
        const double viewWidth=std::max(ChartCanvas().ActualWidth(),800.0),viewHeight=std::max(ChartCanvas().ActualHeight(),600.0),nowSeconds=CurrentSeconds();
        for(std::uint32_t li=0;li<allLines.Size();++li){
            auto line=allLines.GetAt(li).GetObject();if(!line.HasKey(L"notes"))continue;
            auto notes=line.GetNamedArray(L"notes");
            for(std::uint32_t ni=0;ni<notes.Size();++ni){
                auto note=notes.GetAt(ni).GetObject();
                double start=m_document.SecondsAtBeat(::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(note.GetNamedArray(L"startTime")));
                double end=m_document.SecondsAtBeat(::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(note.GetNamedArray(L"endTime")));
                auto pose=judgeTransform.Evaluate(allLines,li,start);
                const double laneX=viewWidth*.5+(static_cast<double>(li)-(allLines.Size()-1)*.5)*std::min(32.0,viewWidth*.045);
                ::Ez::PhiEdit::Core::JudgementNote item{static_cast<std::int32_t>(note.GetNamedNumber(L"type")),start,end,note.GetNamedNumber(L"isFake")!=0,false,false};
                item.x=laneX+pose.x*viewWidth*.22+(note.HasKey(L"positionX")?note.GetNamedNumber(L"positionX"):0)*viewWidth*.38*pose.scaleX;
                item.y=viewHeight*.78-pose.y*viewHeight*.18-(pose.floorPosition-judgeTransform.FloorPosition(line,nowSeconds))/600.0*(viewHeight/16.0);
                item.direction=pose.rotation*::Ez::PhiEdit::Core::Math::DegToRad;
                item.judgeRadius=std::max(12.0,(note.HasKey(L"judgeArea")?note.GetNamedNumber(L"judgeArea"):1.0)*12.0*1.5);
                judgeNotes.push_back(item);
            }
        }
        m_judgement.Reset(std::move(judgeNotes));
        BlockSummary().Text(L"噪域："+Count(root,L"blockAreaList"));
    }

    void MainPage::PushHistory()
    {
        if(m_history.empty()) m_history.push_back(m_document.Serialize());
        if(m_historyIndex+1<m_history.size()) m_history.erase(m_history.begin()+m_historyIndex+1,m_history.end());
        m_history.push_back(m_document.Serialize()); m_historyIndex=m_history.size()-1;
    }

    void MainPage::RestoreHistory()
    {
        m_document=::Ez::PhiEdit::Uwp::ChartDocument::Parse(m_history[m_historyIndex]);
        m_selectedLine=-1; m_selectedNote=-1; UpdateSummary(); RenderChart();
    }

    void MainPage::RenderChart()
    {
        ChartCanvas().Children().Clear();
        if(m_backgroundBrush)ChartCanvas().Background(m_backgroundBrush);
        else ChartCanvas().Background(SolidColorBrush(Windows::UI::Color{255,23,26,32}));
        const double width=std::max(ChartCanvas().ActualWidth(),200.0);
        const double height=std::max(ChartCanvas().ActualHeight(),200.0);
        const double currentSeconds=CurrentSeconds();
        const double beatNow=m_document.root?m_document.BeatAtSeconds(currentSeconds):0.0;
        m_coreChart=::Ez::PhiEdit::Uwp::RpeModelParser::Parse(m_document.root,m_modelErrors);
        auto addLine=[&](double x1,double y1,double x2,double y2,Windows::UI::Color color,double thickness){
            Line shape;shape.X1(x1);shape.Y1(y1);shape.X2(x2);shape.Y2(y2);
            shape.Stroke(SolidColorBrush(color));shape.StrokeThickness(thickness);
            ChartCanvas().Children().Append(shape);
        };
        if(m_backgroundBrush){
            Windows::UI::Xaml::Shapes::Rectangle overlay;overlay.Width(width);overlay.Height(height);
            overlay.Fill(SolidColorBrush(Windows::UI::Color{255,0,0,0}));overlay.Opacity(0.58);
            ChartCanvas().Children().Append(overlay);
        }
        if(m_document.root&&m_document.root.HasKey(L"blockAreaList")){
            auto toSeconds=[&](Windows::Data::Json::JsonArray const&tuple){
                if(tuple.Size()!=3)return 0.0;
                auto b=::Ez::PhiEdit::Core::NormalizeBeats({
                    static_cast<std::int64_t>(tuple.GetAt(0).GetNumber()),
                    static_cast<std::int64_t>(tuple.GetAt(1).GetNumber()),
                    static_cast<std::int64_t>(tuple.GetAt(2).GetNumber())});
                return ::Ez::PhiEdit::Core::BeatsToSeconds(m_coreChart.BPMList,b);
            };
            ::Ez::PhiEdit::Core::Polygon viewport;
            viewport.points={{-675,-450},{675,-450},{675,450},{-675,450}};
            auto mask=::Ez::PhiEdit::Uwp::EvaluateBlockAreaMaskAtTime(
                m_document.root.GetNamedArray(L"blockAreaList"),currentSeconds,toSeconds,viewport);
            for(auto const&polygon:mask){
                Windows::UI::Xaml::Shapes::Polygon shape;
                Windows::UI::Xaml::Media::PointCollection points;
                for(auto const&point:polygon.points)
                    points.Append(Windows::Foundation::Point{static_cast<float>(width*0.5+point.x*width/1350.0),static_cast<float>(height*0.5-point.y*height/900.0)});
                shape.Points(points);shape.Fill(SolidColorBrush(Windows::UI::Color{34,85,125,245}));
                shape.Stroke(SolidColorBrush(Windows::UI::Color{115,110,150,255}));shape.StrokeThickness(1.25);
                shape.IsHitTestVisible(false);ChartCanvas().Children().Append(shape);
            }
        }
        auto yForBeat=[&](double beat){return height-30.0-(height-70.0)*(beat/16.0);};
        auto eventValue=[&](JsonObject const& line,wchar_t const* key,double beat,double fallback){
            if(!line.HasKey(L"eventLayers")||line.GetNamedArray(L"eventLayers").Size()==0)return fallback;
            auto layer=line.GetNamedArray(L"eventLayers").GetAt(0).GetObject();
            if(!layer.HasKey(key))return fallback;
            auto events=layer.GetNamedArray(key);double value=fallback;
            for(std::uint32_t i=0;i<events.Size();++i){
                auto ev=events.GetAt(i).GetObject();
                if(ev.HasKey(L"isDisabled")&&ev.GetNamedBoolean(L"isDisabled"))continue;
                double a=::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(ev.GetNamedArray(L"startTime"));
                double b=::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(ev.GetNamedArray(L"endTime"));
                double from=ev.GetNamedNumber(L"start"),to=ev.GetNamedNumber(L"end");
                if(beat<a)break;
                if(beat>=b)value=to;
                else {
                    double t=b>a?(beat-a)/(b-a):1.0;t=std::clamp(t,0.0,1.0);
                    if(ev.HasKey(L"bezier")&&ev.GetNamedNumber(L"bezier")==1&&ev.HasKey(L"bezierPoints")){
                        auto p=ev.GetNamedArray(L"bezierPoints");
                        if(p.Size()==4){::Ez::PhiEdit::Core::BezierPoints points{p.GetAt(0).GetNumber(),p.GetAt(1).GetNumber(),p.GetAt(2).GetNumber(),p.GetAt(3).GetNumber()};t=::Ez::PhiEdit::Core::CubicBezierEase(points,t);}
                    }else if(ev.HasKey(L"easingType")){
                        t=::Ez::PhiEdit::Core::EvaluateEasing(static_cast<::Ez::PhiEdit::Core::EasingType>(static_cast<int>(ev.GetNamedNumber(L"easingType"))),t);
                    }
                    value=from+(to-from)*t;break;
                }
            }
            return value;
        };
        for(int beat=0;beat<=16;++beat){
            const double y=yForBeat(beat);
            addLine(12,y,width-12,y,Windows::UI::Color{255,65,73,83},beat%4==0?1.0:0.5);
            TextBlock label;label.Text(to_hstring(beat));label.Foreground(SolidColorBrush(Windows::UI::Color{255,160,170,180}));
            Canvas::SetLeft(label,2);Canvas::SetTop(label,y-9);ChartCanvas().Children().Append(label);
        }
        if(m_document.root){
            auto lines=m_document.Lines();
            for(std::uint32_t li=0;li<lines.Size();++li){
                auto line=lines.GetAt(li).GetObject();
                const double laneX=width*0.5+(static_cast<double>(li)-(lines.Size()-1)*0.5)*std::min(32.0,width*0.045);
                const auto pose=::Ez::PhiEdit::Core::ChartRuntime::EvaluateJudgeLine(m_coreChart,li,currentSeconds);
                const double rot=pose.rotation*3.141592653589793/180.0;
                const double cx=laneX+pose.x*width/1350.0,cy=height*0.78-pose.y*height/900.0,half=width*0.38*pose.scaleX;
                auto toByte=[](double value){return static_cast<std::uint8_t>(std::clamp(value,0.0,255.0));};
                auto lineColor=Windows::UI::Color{toByte(pose.alpha),toByte(pose.color[0]),toByte(pose.color[1]),toByte(pose.color[2])};
                if(li==static_cast<std::uint32_t>(m_selectedLine))lineColor=Windows::UI::Colors::Orange();
                addLine(cx-std::cos(rot)*half,cy-std::sin(rot)*half,cx+std::cos(rot)*half,cy+std::sin(rot)*half,lineColor,2.0);
                if(line.HasKey(L"extended")&&line.GetNamedValue(L"extended").ValueType()==JsonValueType::Object){
                    auto ext=line.GetNamedObject(L"extended");
                    for(auto key:{L"scaleXEvents",L"scaleYEvents",L"colorEvents",L"paintEvents",L"textEvents"}){
                        if(!ext.HasKey(key))continue;
                        auto events=ext.GetNamedArray(key);
                        for(std::uint32_t ei=0;ei<events.Size();++ei){
                            auto ev=events.GetAt(ei).GetObject();if(!ev.HasKey(L"startTime"))continue;
                            double eb=::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(ev.GetNamedArray(L"startTime"));
                            Windows::UI::Xaml::Shapes::Ellipse marker;marker.Width(5);marker.Height(5);marker.Fill(SolidColorBrush(Windows::UI::Color{255,255,190,80}));
                            Canvas::SetLeft(marker,width*0.5+(eb/16.0-0.5)*width*0.9-2.5);
                            Canvas::SetTop(marker,18+li*7);ChartCanvas().Children().Append(marker);
                        }
                    }
                }
                if(!line.HasKey(L"notes")||line.GetNamedValue(L"notes").ValueType()!=JsonValueType::Array)continue;
                auto notes=line.GetNamedArray(L"notes");
                for(std::uint32_t ni=0;ni<notes.Size();++ni){
                    auto note=notes.GetAt(ni).GetObject();if(!note.HasKey(L"startTime"))continue;
                    double nb=::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(note.GetNamedArray(L"startTime"));
                    double endBeat=note.HasKey(L"endTime")?::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(note.GetNamedArray(L"endTime")):nb;
                    double px=note.HasKey(L"positionX")?note.GetNamedNumber(L"positionX"):0.0;
                    const double noteSeconds=m_document.SecondsAtBeat(nb);
                    const double noteFloor=::Ez::PhiEdit::Core::ChartRuntime::EvaluateJudgeLine(m_coreChart,li,noteSeconds).floorPosition;
                    const double currentFloor=pose.floorPosition;
                    const double localX=px*width/1350.0*pose.scaleX;
                    const double localY=(note.HasKey(L"yOffset")?note.GetNamedNumber(L"yOffset"):0.0)*height/900.0;
                    const double scrollY=(noteFloor-currentFloor)/600.0*(height/16.0);
                    const double localTimeOffset=-scrollY+localY;
                    const double x=cx+localX*std::cos(rot)-localTimeOffset*std::sin(rot);
                    const double y=yForBeat(beatNow)+localX*std::sin(rot)+localTimeOffset*std::cos(rot);
                    if(y<-40||y>height+40)continue;
                    int type=note.HasKey(L"type")?static_cast<int>(note.GetNamedNumber(L"type")):1;
                    bool selected=m_multiSelection.Contains({li,ni})||(li==static_cast<std::uint32_t>(m_selectedLine)&&ni==static_cast<std::uint32_t>(m_selectedNote));
                    Windows::UI::Color color=type==2?Windows::UI::Color{255,80,210,170}:type==3?Windows::UI::Color{255,255,170,70}:type==4?Windows::UI::Color{255,100,170,255}:Windows::UI::Color{255,74,190,255};
                    if(selected)color=Windows::UI::Colors::Orange();
                    double size=std::clamp(note.HasKey(L"size")?note.GetNamedNumber(L"size"):1.0,0.25,4.0)*12.0*std::max(.1,(pose.scaleX+pose.scaleY)*.5);
                    if(type==2){
                        const double endSeconds=m_document.SecondsAtBeat(endBeat);
                        const double endFloor=::Ez::PhiEdit::Core::ChartRuntime::EvaluateJudgeLine(m_coreChart,li,endSeconds).floorPosition;
                        const double endY=yForBeat(beatNow)-(endFloor-currentFloor)/600.0*(height/16.0)+localX*std::sin(rot)+localY*std::cos(rot);
                        Windows::UI::Xaml::Shapes::Rectangle hold;hold.Width(size);hold.Height(std::max(8.0,std::abs(endY-y)));
                        hold.Fill(SolidColorBrush(color));hold.Opacity(0.65);
                        Canvas::SetLeft(hold,x-size/2);Canvas::SetTop(hold,std::min(y,endY));ChartCanvas().Children().Append(hold);
                    }
                    Windows::UI::Xaml::Shapes::Ellipse dot;dot.Width(size);dot.Height(size);dot.Fill(SolidColorBrush(color));
                    dot.Stroke(SolidColorBrush(Windows::UI::Colors::White()));dot.StrokeThickness(selected?2.0:1.0);dot.Opacity((pose.alpha/255.0)*(note.HasKey(L"alpha")?note.GetNamedNumber(L"alpha"):255)/255.0);
                    Canvas::SetLeft(dot,x-size/2);Canvas::SetTop(dot,y-size/2);ChartCanvas().Children().Append(dot);
                }
            }
            if(m_document.root.HasKey(L"blockAreaList")){
                auto areas=m_document.root.GetNamedArray(L"blockAreaList");
                auto toSeconds=[&](JsonArray const&t){return m_document.SecondsAtBeat(::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(t));};
                ::Ez::PhiEdit::Core::Polygon viewport{{{-1.25,-1.0},{1.25,-1.0},{1.25,3.2},{-1.25,3.2}}};
                auto mask=::Ez::PhiEdit::Core::EvaluateBlockAreaMaskAtTime(areas,currentSeconds,toSeconds,viewport);
                if(!mask.empty()){
                    Windows::UI::Xaml::Media::PathGeometry geometry;
                    geometry.FillRule(Windows::UI::Xaml::Media::FillRule::EvenOdd);
                    Windows::UI::Xaml::Media::PathFigureCollection figures;
                    for(auto const&polygon:mask){
                        if(polygon.points.size()<3)continue;
                        Windows::UI::Xaml::Media::PathFigure figure;
                        figure.StartPoint(Windows::Foundation::Point{static_cast<float>(width*.5+polygon.points[0].x*width*.4),static_cast<float>(height*.78-polygon.points[0].y*height*.25)});
                        Windows::UI::Xaml::Media::PolyLineSegment segment;
                        Windows::UI::Xaml::Media::PointCollection points;
                        for(std::size_t pi=1;pi<polygon.points.size();++pi)points.Append(Windows::Foundation::Point{static_cast<float>(width*.5+polygon.points[pi].x*width*.4),static_cast<float>(height*.78-polygon.points[pi].y*height*.25)});
                        segment.Points(points);figure.Segments().Append(segment);figure.IsClosed(true);figures.Append(figure);
                    }
                    geometry.Figures(figures);
                    Windows::UI::Xaml::Shapes::Path maskShape;maskShape.Data(geometry);
                    maskShape.Fill(SolidColorBrush(Windows::UI::Color{55,220,90,210}));
                    maskShape.Stroke(SolidColorBrush(Windows::UI::Color{150,220,90,210}));maskShape.StrokeThickness(1.0);
                    ChartCanvas().Children().Append(maskShape);
                }
                for(std::uint32_t i=0;i<areas.Size();++i){
                    auto area=areas.GetAt(i).GetObject();auto polygon=::Ez::PhiEdit::Core::EvaluateBlockAreaAtTime(area,currentSeconds,toSeconds);
                    Windows::UI::Xaml::Shapes::Polygon outline;Windows::UI::Xaml::Media::PointCollection points;
                    for(auto const&v:polygon.points)points.Append(Windows::Foundation::Point{static_cast<float>(width*.5+v.x*width*.4),static_cast<float>(height*.78-v.y*height*.25)});
                    outline.Points(points);outline.Fill(SolidColorBrush(Windows::UI::Color{0,220,90,210}));
                    outline.Stroke(SolidColorBrush(Windows::UI::Color{150,220,90,210}));outline.StrokeThickness(1.0);
                    ChartCanvas().Children().Append(outline);
                }
            }
        }
        addLine(12,yForBeat(beatNow),width-12,yForBeat(beatNow),Windows::UI::Colors::Orange(),1.5);
    }

    void MainPage::Undo_Click(IInspectable const&,RoutedEventArgs const&){if(m_historyIndex>0){--m_historyIndex;RestoreHistory();SetStatus(L"已撤销",L"已恢复到上一个谱面快照。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Informational);}}
    void MainPage::Redo_Click(IInspectable const&,RoutedEventArgs const&){if(m_historyIndex+1<m_history.size()){++m_historyIndex;RestoreHistory();SetStatus(L"已重做",L"已恢复到下一个谱面快照。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Informational);}}
    void MainPage::Play_Click(IInspectable const&,RoutedEventArgs const&){if(!m_audioPlayer){SetStatus(L"尚未加载音乐",L"请先加载谱面音乐，再启动同步播放。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Warning);return;}m_audioPlayer.Play();m_playbackTimer.Start();}
    void MainPage::Stop_Click(IInspectable const&,RoutedEventArgs const&){if(m_audioPlayer){m_audioPlayer.Pause();m_audioPlayer.PlaybackSession().Position(Windows::Foundation::TimeSpan{0});}m_playbackTimer.Stop();m_judgement.ResetJudgements();m_loading=true;TimelineSlider().Value(0);m_loading=false;TimeText().Text(L"00:00.000");RenderChart();}
    void MainPage::Judge_Click(IInspectable const&,RoutedEventArgs const&){auto grade=m_judgement.HitNearest(CurrentSeconds());hstring label=L"未命中";switch(grade){case ::Ez::PhiEdit::Core::JudgementGrade::Perfect:label=L"PERFECT";break;case ::Ez::PhiEdit::Core::JudgementGrade::Good:label=L"GOOD";break;case ::Ez::PhiEdit::Core::JudgementGrade::Bad:label=L"BAD";break;case ::Ez::PhiEdit::Core::JudgementGrade::Fake:label=L"FAKE";break;case ::Ez::PhiEdit::Core::JudgementGrade::AlreadyHit:label=L"已判定";break;default:break;}JudgeResultText().Text(label);}
    void MainPage::AutoPlay_Click(IInspectable const&,RoutedEventArgs const&){m_autoPlay=!m_autoPlay;AutoPlayButton().Label(m_autoPlay?L"自动游玩：开":L"自动游玩：关");m_judgement.ResetJudgements();SetStatus(L"自动游玩",m_autoPlay?L"播放期间将自动判定音符。":L"自动游玩已关闭。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Informational);}
    void MainPage::TimelineSlider_ValueChanged(IInspectable const&,Windows::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const&args){if(m_loading)return;const double seconds=args.NewValue();if(m_audioPlayer)m_audioPlayer.PlaybackSession().Position(std::chrono::duration_cast<Windows::Foundation::TimeSpan>(std::chrono::duration<double>(seconds)));TimeText().Text(FormatTime(seconds));m_judgement.Tick(seconds,m_autoPlay);RenderChart();}
    double MainPage::CurrentSeconds() const
    {
        if(m_audioPlayer) return m_audioPlayer.PlaybackSession().Position().count()/10000000.0;
        return TimelineSlider().Value();
    }

    void MainPage::UpdatePlaybackPosition()
    {
        if(!m_audioPlayer) return;
        const double seconds=CurrentSeconds();
        m_loading=true;
        if(m_audioPlayer && m_audioPlayer.PlaybackSession().NaturalDuration().count()>0)
            TimelineSlider().Maximum(std::max(1.0,m_audioPlayer.PlaybackSession().NaturalDuration().count()/10000000.0));
        TimelineSlider().Value(seconds);
        m_loading=false;
        TimeText().Text(FormatTime(seconds));PlaybackText().Text(FormatTime(seconds));
        m_judgement.Tick(seconds,m_autoPlay);
        auto stats=m_judgement.Stats();
        JudgeResultText().Text(L"PERFECT "+to_hstring(stats.perfect)+L" · GOOD "+to_hstring(stats.good)+L" · BAD "+to_hstring(stats.bad)+L" · MISS "+to_hstring(stats.miss));
        RenderChart();
    }

    fire_and_forget MainPage::ImportZip_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto lifetime=get_strong();
        FileOpenPicker picker;picker.SuggestedStartLocation(PickerLocationId::Downloads);picker.FileTypeFilter().Append(L".zip");
        auto archive=co_await picker.PickSingleFileAsync();if(!archive)co_return;
        try{
            auto local=ApplicationData::Current().LocalFolder();
            auto root=co_await local.CreateFolderAsync(L"PhiEditPackages",CreationCollisionOption::OpenIfExists);
            auto folder=co_await root.CreateFolderAsync(L"Package_"+to_hstring(std::chrono::steady_clock::now().time_since_epoch().count()),CreationCollisionOption::GenerateUniqueName);
            co_await ::Ez::PhiEdit::Uwp::ZipPackage::ExtractAsync(archive,folder);
            co_await ::Ez::PhiEdit::Uwp::ChartPackage::LoadAsync(folder,m_chartPackage);
            auto chart=m_chartPackage.chartFile;
            auto content=co_await FileIO::ReadTextAsync(chart);auto doc=::Ez::PhiEdit::Uwp::ChartDocument::Parse(content);
            m_currentFile=chart;m_packageFolder=folder;SetDocument(doc);
            if(m_chartPackage.musicFile){
                m_audioPlayer=Windows::Media::Playback::MediaPlayer();m_audioPlayer.AutoPlay(false);
                m_audioPlayer.Source(Windows::Media::Core::MediaSource::CreateFromStorageFile(m_chartPackage.musicFile));
                AudioPlayerElement().SetMediaPlayer(m_audioPlayer);m_playbackTimer.Start();
            }
            if(m_chartPackage.backgroundFile){
                try{
                    auto stream=co_await m_chartPackage.backgroundFile.OpenAsync(FileAccessMode::Read);
                    Windows::UI::Xaml::Media::Imaging::BitmapImage bitmap;co_await bitmap.SetSourceAsync(stream);
                    m_backgroundBrush=Windows::UI::Xaml::Media::ImageBrush();m_backgroundBrush.ImageSource(bitmap);
                    m_backgroundBrush.Stretch(Windows::UI::Xaml::Media::Stretch::UniformToFill);m_backgroundBrush.Opacity(0.35);
                }catch(...){m_backgroundBrush=nullptr;}
            }
            ResourceText().Text(L"资源："+to_hstring(m_chartPackage.resources.size())+L" 项，纹理："+to_hstring(m_chartPackage.textures.size()));
            SetStatus(L"ZIP 谱包已导入",L"已载入 RPE JSON，并建立音乐、背景、extra.json 与纹理资源索引。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"ZIP 导入失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }
    fire_and_forget MainPage::ConvertOfficial_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto lifetime=get_strong();FileOpenPicker picker;picker.SuggestedStartLocation(PickerLocationId::Downloads);
        picker.FileTypeFilter().Append(L".json");auto file=co_await picker.PickSingleFileAsync();if(!file)co_return;
        try{
            auto text=co_await FileIO::ReadTextAsync(file);
            auto root=JsonObject::Parse(text);
            std::vector<hstring> parseErrors;
            auto official=::Ez::PhiEdit::Uwp::OfficialChartParser::Parse(root,parseErrors);
            ::Ez::PhiEdit::Core::OfficialConvertOptions options;options.meta.name=winrt::to_string(file.DisplayName());
            auto converted=::Ez::PhiEdit::Core::OfficialConverter::Convert(official,options);
            auto serialized=::Ez::PhiEdit::Uwp::RpeChartSerializer::Serialize(converted.chart);
            ::Ez::PhiEdit::Uwp::ChartDocument document;document.root=serialized;
            m_currentFile=nullptr;m_packageFolder=nullptr;m_chartPackage=::Ez::PhiEdit::Uwp::ChartPackage{};m_backgroundBrush=nullptr;
            SetDocument(document);
            std::wstring message=L"已转换 "+std::to_wstring(official.judgeLineList.size())+L" 条判定线、"+std::to_wstring(converted.chart.blockAreaList.size())+L" 个噪域。";
            const auto warningCount=parseErrors.size()+converted.errorMessages.size();
            if(warningCount)message+=L" 警告 "+std::to_wstring(warningCount)+L" 项，可在状态信息中查看。";
            SetStatus(L"官方谱转换完成",winrt::hstring(message),warningCount?Microsoft::UI::Xaml::Controls::InfoBarSeverity::Warning:Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"官方谱导入失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    fire_and_forget MainPage::OpenChart_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto lifetime=get_strong();
        FileOpenPicker picker;picker.SuggestedStartLocation(PickerLocationId::DocumentsLibrary);
        picker.FileTypeFilter().Append(L".json");picker.FileTypeFilter().Append(L".rpe");
        auto file=co_await picker.PickSingleFileAsync();if(!file)co_return;
        try{
            auto text=co_await FileIO::ReadTextAsync(file);
            auto doc=::Ez::PhiEdit::Uwp::ChartDocument::Parse(text);
            m_currentFile=file;m_packageFolder=nullptr;m_chartPackage=::Ez::PhiEdit::Uwp::ChartPackage{};m_backgroundBrush=nullptr;SetDocument(doc);
            SetStatus(L"谱面已加载",L"RPE JSON 已解析；未知字段会随原始 JSON 一起保留。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const& e){SetStatus(L"打开失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    fire_and_forget MainPage::SaveChart_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto lifetime=get_strong();if(!m_document.root)co_return;
        FileSavePicker picker;picker.SuggestedStartLocation(PickerLocationId::DocumentsLibrary);
        picker.SuggestedFileName(m_currentFile?m_currentFile.Name():L"chart.json");
        picker.FileTypeChoices().Insert(L"RPE JSON",single_threaded_vector<hstring>({L".json"}));
        picker.FileTypeChoices().Insert(L"RPE ZIP 谱包",single_threaded_vector<hstring>({L".zip"}));
        auto file=co_await picker.PickSaveFileAsync();if(!file)co_return;
        try{
            if(file.FileType()==L".zip"){
                StorageFolder packageRoot=m_packageFolder;
                if(packageRoot){
                    if(m_currentFile)co_await FileIO::WriteTextAsync(m_currentFile,m_document.Serialize());
                }else{
                    auto local=ApplicationData::Current().LocalFolder();
                    packageRoot=co_await local.CreateFolderAsync(L"PhiEditExport_"+to_hstring(std::chrono::steady_clock::now().time_since_epoch().count()),CreationCollisionOption::GenerateUniqueName);
                    auto chartFile=co_await packageRoot.CreateFileAsync(L"chart.json",CreationCollisionOption::ReplaceExisting);
                    co_await FileIO::WriteTextAsync(chartFile,m_document.Serialize());
                    if(m_resources.assetsFolder)co_await ::Ez::PhiEdit::Uwp::ResourcePackage::CopyFolderRecursiveAsync(m_resources.assetsFolder,packageRoot);
                }
                co_await ::Ez::PhiEdit::Uwp::ZipPackage::CreateAsync(packageRoot,file);
                SetStatus(L"谱包导出完成",L"已将 RPE JSON 与包内资源重新打包为 ZIP。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
            }else{
                co_await FileIO::WriteTextAsync(file,m_document.Serialize());
                m_currentFile=file;m_packageFolder=nullptr;
                SetStatus(L"保存完成",L"已写入编辑后的 RPE JSON。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
            }
        }catch(hresult_error const&e){SetStatus(L"保存失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    fire_and_forget MainPage::OpenAudio_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto lifetime=get_strong();FileOpenPicker picker;picker.SuggestedStartLocation(PickerLocationId::MusicLibrary);
        for(auto ext:{L".mp3",L".wav",L".m4a",L".aac",L".flac",L".ogg"})picker.FileTypeFilter().Append(ext);
        auto file=co_await picker.PickSingleFileAsync();if(!file)co_return;
        try{
            m_audioPlayer=Windows::Media::Playback::MediaPlayer();m_audioPlayer.AutoPlay(false);
            m_audioPlayer.Source(Windows::Media::Core::MediaSource::CreateFromStorageFile(file));
            AudioPlayerElement().SetMediaPlayer(m_audioPlayer);
            m_playbackTimer.Start();
            SetStatus(L"音乐已加载",L"已载入音频；播放位置将驱动画布播放头。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"音乐加载失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    fire_and_forget MainPage::ImportResources_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto lifetime=get_strong();FolderPicker picker;picker.SuggestedStartLocation(PickerLocationId::DocumentsLibrary);picker.FileTypeFilter().Append(L"*");
        auto folder=co_await picker.PickSingleFolderAsync();if(!folder)co_return;
        try{
            auto local=ApplicationData::Current().LocalFolder();
            auto target=co_await local.CreateFolderAsync(L"PhiEditResources",CreationCollisionOption::OpenIfExists);
            co_await ::Ez::PhiEdit::Uwp::ResourcePackage::CopyFolderRecursiveAsync(folder,target);m_resources.assetsFolder=target;
            auto files=co_await target.GetFilesAsync();std::uint32_t copied=files.Size();
            ResourceText().Text(L"资源："+to_hstring(copied)+L" 个文件（已复制到应用本地资源目录）");
            SetStatus(L"资源导入完成",L"已导入所选文件夹的顶层文件；子目录和 ZIP 谱包暂未处理。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"资源导入失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    bool MainPage::IsFingerTouchingBlockArea(Windows::Foundation::Point const& point) const
    {
        if(!m_document.root||!m_document.root.HasKey(L"blockAreaList"))return false;
        const double width=std::max(ChartCanvas().ActualWidth(),1.0),height=std::max(ChartCanvas().ActualHeight(),1.0);
        ::Ez::PhiEdit::Core::Math::Point chartPoint{(point.X-width*.5)/(width*.4),(height*.78-point.Y)/(height*.25)};
        auto areas=m_document.root.GetNamedArray(L"blockAreaList");
        auto toSeconds=[&](JsonArray const&t){return m_document.SecondsAtBeat(::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(t));};
        bool inNormal=false;std::uint32_t invertCount=0;
        for(std::uint32_t i=0;i<areas.Size();++i){auto area=areas.GetAt(i).GetObject();if(!::Ez::PhiEdit::Core::IsBlockAreaActiveAt(area,CurrentSeconds(),toSeconds))continue;
            auto polygon=::Ez::PhiEdit::Core::EvaluateBlockAreaAtTime(area,CurrentSeconds(),toSeconds);
            if(!::Ez::PhiEdit::Core::PointInPolygon(polygon,chartPoint))continue;
            if(area.HasKey(L"isInvert")&&area.GetNamedBoolean(L"isInvert"))++invertCount;else inNormal=true;
        }
        return inNormal!=(invertCount==1);
    }

    void MainPage::Preview_Click(IInspectable const&,RoutedEventArgs const&){m_previewMode=!m_previewMode;m_pointerDown=false;m_fingerGlitched=false;PreviewButton().Label(m_previewMode?L"退出模拟":L"进入模拟");m_multiSelection.Clear();SetStatus(L"谱面模拟",m_previewMode?L"Tap/Hold 点击判定、Drag 按住判定、Flick 快速划过判定；激活噪域会污染当前触点。":L"已退出模拟模式，画布恢复编辑操作。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Informational);}
    void MainPage::ChartCanvas_PointerMoved(IInspectable const&,Windows::UI::Xaml::Input::PointerRoutedEventArgs const&args){if(!m_previewMode||!m_pointerDown)return;auto p=args.GetCurrentPoint(ChartCanvas()).Position();m_fingerGlitched=m_fingerGlitched||IsFingerTouchingBlockArea(p);m_judgement.PointerMove(CurrentSeconds(),true,m_fingerGlitched,p.X,p.Y,m_lastPointer.X,m_lastPointer.Y);m_lastPointer=p;args.Handled(true);}
    void MainPage::ChartCanvas_PointerReleased(IInspectable const&,Windows::UI::Xaml::Input::PointerRoutedEventArgs const&args){if(!m_previewMode||!m_pointerDown)return;m_pointerDown=false;m_judgement.PointerRelease(CurrentSeconds());m_fingerGlitched=false;args.Handled(true);}

    void MainPage::ChartCanvas_SizeChanged(IInspectable const&,SizeChangedEventArgs const&){RenderChart();}

    void MainPage::ChartCanvas_PointerPressed(IInspectable const&,Windows::UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        if(!m_document.root)return;
        auto point=args.GetCurrentPoint(ChartCanvas()).Position();
        if(m_previewMode){m_pointerDown=true;m_lastPointer=point;ChartCanvas().CapturePointer(args.Pointer());m_fingerGlitched=IsFingerTouchingBlockArea(point);m_judgement.PointerPress(CurrentSeconds(),point.X,point.Y,m_fingerGlitched);args.Handled(true);return;}
        const double width=ChartCanvas().ActualWidth(),height=ChartCanvas().ActualHeight();
        const double beat=std::clamp((height-30.0-point.Y)/(height-70.0)*16.0,0.0,16.0);
        m_noteTool=static_cast<std::int32_t>(NoteTypeBox().SelectedIndex())+1;
        const double px=std::clamp((point.X-width*0.5)/(width*0.42),-1.0,1.0);
        auto lines=m_document.Lines();
        double best=18.0;std::int32_t foundLine=-1,foundNote=-1;
        for(std::uint32_t li=0;li<lines.Size();++li){
            auto line=lines.GetAt(li).GetObject();if(!line.HasKey(L"notes"))continue;
            auto notes=line.GetNamedArray(L"notes");
            for(std::uint32_t ni=0;ni<notes.Size();++ni){
                auto note=notes.GetAt(ni).GetObject();if(!note.HasKey(L"startTime"))continue;
                auto time=note.GetNamedArray(L"startTime");if(time.Size()!=3)continue;
                double nb=::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(time);
                double nx=width*0.5+(note.HasKey(L"positionX")?note.GetNamedNumber(L"positionX"):0.0)*width*0.42;
                double ny=height-30.0-(height-70.0)*(nb/16.0);
                double distance=std::hypot(point.X-nx,point.Y-ny);
                if(distance<best){best=distance;foundLine=li;foundNote=ni;}
            }
        }
        if(foundNote>=0){
            const auto modifiers=static_cast<std::uint32_t>(args.KeyModifiers());
            const bool control=(modifiers&static_cast<std::uint32_t>(Windows::System::VirtualKeyModifiers::Control))!=0;
            if(!control)m_multiSelection.Clear();
            if(control)m_multiSelection.Toggle({static_cast<std::uint32_t>(foundLine),static_cast<std::uint32_t>(foundNote)});
            else m_multiSelection.Add({static_cast<std::uint32_t>(foundLine),static_cast<std::uint32_t>(foundNote)});
            m_selectedLine=foundLine;m_selectedNote=foundNote;
            SelectionText().Text(L"已选择 "+to_hstring(m_multiSelection.Size())+L" 个音符");
            auto selected=m_document.NoteAt(foundLine,foundNote);
            NotePositionBox().Text(to_hstring(selected.GetNamedNumber(L"positionX")));
            NoteSizeBox().Text(to_hstring(selected.GetNamedNumber(L"size")));
            NoteAlphaBox().Text(to_hstring(selected.GetNamedNumber(L"alpha")));
            NoteSpeedBox().Text(to_hstring(selected.GetNamedNumber(L"speed")));
            NoteStartBox().Text(to_hstring(::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(selected.GetNamedArray(L"startTime"))));
            NoteEndBox().Text(to_hstring(::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(selected.GetNamedArray(L"endTime"))));
            NoteTypeBox().SelectedIndex(static_cast<int>(selected.GetNamedNumber(L"type"))-1);
            RenderChart();return;}
        m_document.AddNote(0,beat,px,m_noteTool,1.0);PushHistory();m_selectedLine=0;
        m_selectedNote=static_cast<std::int32_t>(m_document.Lines().GetAt(0).GetObject().GetNamedArray(L"notes").Size()-1);
        SelectionText().Text(L"新建 Tap · "+to_hstring(beat)+L" 拍");
        UpdateSummary();RenderChart();
    }


    void MainPage::ApplyNote_Click(IInspectable const&,RoutedEventArgs const&)
    {
        std::vector<::Ez::PhiEdit::Core::NoteAddress> targets(m_multiSelection.Items().begin(),m_multiSelection.Items().end());
        if(targets.empty()&&m_selectedLine>=0&&m_selectedNote>=0)targets.push_back({static_cast<std::uint32_t>(m_selectedLine),static_cast<std::uint32_t>(m_selectedNote)});
        if(targets.empty())return;
        try{
            auto number=[](hstring const& text,double fallback){wchar_t* end=nullptr;double v=std::wcstod(text.c_str(),&end);return end==text.c_str()?fallback:v;};
            const double startBeat=number(NoteStartBox().Text(),0),endBeat=number(NoteEndBox().Text(),startBeat);
            const double position=number(NotePositionBox().Text(),0),size=number(NoteSizeBox().Text(),1);
            const double alpha=number(NoteAlphaBox().Text(),255),speed=number(NoteSpeedBox().Text(),1);
            const double type=NoteTypeBox().SelectedIndex()+1;
            for(auto const&target:targets){
                m_document.SetNoteNumber(target.line,target.note,L"positionX",position);
                m_document.SetNoteNumber(target.line,target.note,L"size",size);
                m_document.SetNoteNumber(target.line,target.note,L"alpha",alpha);
                m_document.SetNoteNumber(target.line,target.note,L"speed",speed);
                m_document.SetNoteNumber(target.line,target.note,L"type",type);
                m_document.SetNoteTime(target.line,target.note,startBeat,endBeat);
            }
            PushHistory();UpdateSummary();RenderChart();
            SetStatus(L"批量属性已应用",L"已将属性应用到 "+to_hstring(targets.size())+L" 个音符。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"属性更新失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    void MainPage::CopyNote_Click(IInspectable const&,RoutedEventArgs const&)
    {
        m_multiClipboard.Clear();
        const auto& addresses=m_multiSelection.Items();
        if(addresses.empty()&&m_selectedLine>=0&&m_selectedNote>=0){auto n=m_document.NoteAt(m_selectedLine,m_selectedNote);m_multiClipboard.Add(n,::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(n.GetNamedArray(L"startTime")),::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(n.GetNamedArray(L"endTime")));}
        else for(auto const&a:addresses){auto n=m_document.NoteAt(a.line,a.note);m_multiClipboard.Add(n,::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(n.GetNamedArray(L"startTime")),::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(n.GetNamedArray(L"endTime")));}
        if(!m_multiClipboard.Empty())SetStatus(L"已复制选择集",L"复制了 "+to_hstring(m_multiClipboard.Size())+L" 个音符，粘贴时保留相对拍数。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
    }
    void MainPage::PasteNote_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(m_multiClipboard.Empty()||m_selectedLine<0)return;
        try{
            double target=m_selectedNote>=0?::Ez::PhiEdit::Uwp::ChartDocument::BeatValue(m_document.NoteAt(m_selectedLine,m_selectedNote).GetNamedArray(L"startTime"))+.25:m_document.BeatAtSeconds(CurrentSeconds());
            auto lines=m_document.Lines();auto line=lines.GetAt(m_selectedLine).GetObject();auto notes=line.GetNamedArray(L"notes");
            m_multiClipboard.Paste(target,[&](JsonObject const&source,double start,double end){auto copy=source;copy.Insert(L"startTime",::Ez::PhiEdit::Uwp::ChartDocument::MakeTime(start));copy.Insert(L"endTime",::Ez::PhiEdit::Uwp::ChartDocument::MakeTime(end));notes.Append(copy);});
            line.Insert(L"notes",notes);lines.SetAt(m_selectedLine,line);m_document.root.Insert(L"judgeLineList",lines);
            m_multiSelection.Clear();m_selectedNote=static_cast<std::int32_t>(notes.Size()-1);m_multiSelection.Add({static_cast<std::uint32_t>(m_selectedLine),static_cast<std::uint32_t>(m_selectedNote)});
            PushHistory();UpdateSummary();RenderChart();
        }catch(hresult_error const&e){SetStatus(L"粘贴失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }
    void MainPage::AddJudgeLine_Click(IInspectable const&,RoutedEventArgs const&)
    {m_document.AddJudgeLine();PushHistory();UpdateSummary();RenderChart();SetStatus(L"判定线已添加",L"已创建包含四个基础事件层的判定线。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);}

    void MainPage::RemoveJudgeLine_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(m_selectedLine<0)return;
        m_document.RemoveJudgeLine(m_selectedLine);PushHistory();m_selectedLine=-1;m_selectedNote=-1;
        SelectionText().Text(L"无");UpdateSummary();RenderChart();
    }

    void MainPage::AddEvents_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(!m_document.root)return;
        auto line=m_selectedLine>=0?m_selectedLine:0;
        double beat=m_document.BeatAtSeconds(CurrentSeconds());
        try{
            m_document.AddNumberEvent(line,0,L"moveX",beat,beat+4,-0.2,0.2,1);
            m_document.AddNumberEvent(line,0,L"moveY",beat,beat+4,0,0.15,1);
            m_document.AddNumberEvent(line,0,L"rotate",beat,beat+4,0,15,1);
            m_document.AddNumberEvent(line,0,L"alpha",beat,beat+4,255,255,1);
            m_document.AddNumberEvent(line,0,L"speed",beat,beat+4,10,10,1);
            m_document.AddNumberEvent(line,0,L"scaleX",beat,beat+4,1,1.2,1);
            m_document.AddNumberEvent(line,0,L"scaleY",beat,beat+4,1,1.2,1);
            m_document.AddColorEvent(line,beat,beat+4,{255,255,255},{100,180,255});
            m_document.AddTextEvent(line,beat,beat+4,L"PhiEdit",L"Ez:PhiEdit");
            PushHistory();
            UpdateSummary();RenderChart();
            SetStatus(L"事件组已添加",L"已在当前拍附近创建基础与扩展数值事件示例；可继续在 JSON 中精调事件。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"事件创建失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    void MainPage::AddBlockArea_Click(IInspectable const&,RoutedEventArgs const&)
    {
        double beat=m_document.root?m_document.BeatAtSeconds(CurrentSeconds()):0;
        m_document.AddBlockArea(beat,beat+4,-0.5,-0.5,0.5,0.5);PushHistory();UpdateSummary();RenderChart();
    }

    void MainPage::ValidateChart_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto errors=m_document.Validate();
        if(errors.empty()){ValidationText().Text(L"校验：基础结构通过");SetStatus(L"校验完成",L"基础结构检查未发现问题。此检查不等同于完整 RPE 规范校验。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);}
        else{ValidationText().Text(L"校验：发现 "+to_hstring(errors.size())+L" 个问题");SetStatus(L"谱面校验结果",errors.front(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Warning);}
    }

    void MainPage::AddBpm_Click(IInspectable const&,RoutedEventArgs const&)
    {
        wchar_t* end=nullptr;double bpm=std::wcstod(BpmInputBox().Text().c_str(),&end);
        if(end==BpmInputBox().Text().c_str()||bpm<=0){SetStatus(L"BPM 无效",L"请输入大于 0 的 BPM 数值。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Warning);return;}
        double beat=m_document.root?m_document.BeatAtSeconds(CurrentSeconds()):0;
        try{m_document.AddBpm(beat,bpm);PushHistory();UpdateSummary();RenderChart();SetStatus(L"BPM 已添加",L"新 BPM 节点已插入并按拍数排序。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);}
        catch(hresult_error const&e){SetStatus(L"BPM 添加失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    void MainPage::DeleteNote_Click(IInspectable const&,RoutedEventArgs const&)
    {
        std::vector<::Ez::PhiEdit::Core::NoteAddress> selected(m_multiSelection.Items().begin(),m_multiSelection.Items().end());
        if(selected.empty()&&m_selectedLine>=0&&m_selectedNote>=0)selected.push_back({static_cast<std::uint32_t>(m_selectedLine),static_cast<std::uint32_t>(m_selectedNote)});
        if(selected.empty())return;
        std::sort(selected.begin(),selected.end(),[](auto const&a,auto const&b){return a.line>b.line||(a.line==b.line&&a.note>b.note);});
        for(auto const&a:selected)m_document.RemoveNote(static_cast<std::int32_t>(a.line),static_cast<std::int32_t>(a.note));
        m_multiSelection.Clear();m_selectedLine=-1;m_selectedNote=-1;PushHistory();SelectionText().Text(L"无");UpdateSummary();RenderChart();
    }

}

#include "MainPage.g.cpp"
