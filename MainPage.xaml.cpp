#include "MainPage.xaml.h"
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Media.Core.h>
#include <winrt/Windows.Media.Playback.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Threading.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <limits>
#include <cstdlib>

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

    void MainPage::SetDocument(Ez::PhiEdit::Uwp::ChartDocument const& document)
    {
        m_document=document; m_selectedLine=-1; m_selectedNote=-1;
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
        m_document=Ez::PhiEdit::Uwp::ChartDocument::Parse(m_history[m_historyIndex]);
        m_selectedLine=-1; m_selectedNote=-1; UpdateSummary(); RenderChart();
    }

    void MainPage::RenderChart()
    {
        ChartCanvas().Children().Clear();
        const double width=std::max(ChartCanvas().ActualWidth(),200.0);
        const double height=std::max(ChartCanvas().ActualHeight(),200.0);
        auto addLine=[&](double x1,double y1,double x2,double y2,Windows::UI::Color color,double thickness){
            Line shape; shape.X1(x1);shape.Y1(y1);shape.X2(x2);shape.Y2(y2);
            shape.Stroke(SolidColorBrush(color));shape.StrokeThickness(thickness);
            ChartCanvas().Children().Append(shape);
        };
        const double judgeY=height*0.78;
        addLine(12,judgeY,width-12,judgeY,Windows::UI::Colors::White(),2.0);
        for(int beat=0;beat<=16;++beat){
            const double y=height-30.0-(height-70.0)*(beat/16.0);
            addLine(12,y,width-12,y,Windows::UI::Color{255,65,73,83},beat%4==0?1.0:0.5);
            TextBlock label;label.Text(to_hstring(beat));label.Foreground(SolidColorBrush(Windows::UI::Color{255,160,170,180}));
            Canvas::SetLeft(label,2);Canvas::SetTop(label,y-9);ChartCanvas().Children().Append(label);
        }
        if(m_document.root){
            auto lines=m_document.Lines();
            for(std::uint32_t li=0;li<lines.Size();++li){
                auto line=lines.GetAt(li).GetObject();
                if(!line.HasKey(L"notes")||line.GetNamedValue(L"notes").ValueType()!=JsonValueType::Array) continue;
                auto notes=line.GetNamedArray(L"notes");
                for(std::uint32_t ni=0;ni<notes.Size();++ni){
                    auto note=notes.GetAt(ni).GetObject();
                    if(!note.HasKey(L"startTime")) continue;
                    auto time=note.GetNamedArray(L"startTime");
                    if(time.Size()!=3) continue;
                    const double beat=Ez::PhiEdit::Uwp::ChartDocument::BeatValue(time);
                    const double px=note.HasKey(L"positionX")?note.GetNamedNumber(L"positionX"):0.0;
                    const double x=width*0.5+std::clamp(px,-1.0,1.0)*width*0.42;
                    const double y=height-30.0-(height-70.0)*(beat/16.0);
                    if(y<0||y>height) continue;
                    Ellipse dot;dot.Width(12);dot.Height(12);
                    dot.Fill(SolidColorBrush(li==static_cast<std::uint32_t>(m_selectedLine)&&ni==static_cast<std::uint32_t>(m_selectedNote)
                        ?Windows::UI::Colors::Orange:Windows::UI::Color{255,74,190,255}));
                    dot.Stroke(SolidColorBrush(Windows::UI::Colors::White()));dot.StrokeThickness(1);
                    Canvas::SetLeft(dot,x-6);Canvas::SetTop(dot,y-6);ChartCanvas().Children().Append(dot);
                }
            }
        }
        const double seconds=CurrentSeconds();
        const double beat=m_document.root?m_document.BeatAtSeconds(seconds):0.0;
        const double playY=height-30.0-(height-70.0)*(beat/16.0);
        addLine(12,playY,width-12,playY,Windows::UI::Colors::Orange(),1.5);
    }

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
        TimelineSlider().Value(seconds);
        m_loading=false;
        TimeText().Text(FormatTime(seconds));PlaybackText().Text(FormatTime(seconds));
        RenderChart();
    }

    fire_and_forget MainPage::OpenChart_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto lifetime=get_strong();
        FileOpenPicker picker;picker.SuggestedStartLocation(PickerLocationId::DocumentsLibrary);
        picker.FileTypeFilter().Append(L".json");picker.FileTypeFilter().Append(L".rpe");
        auto file=co_await picker.PickSingleFileAsync();if(!file)co_return;
        try{
            auto text=co_await FileIO::ReadTextAsync(file);
            auto doc=Ez::PhiEdit::Uwp::ChartDocument::Parse(text);
            m_currentFile=file;SetDocument(doc);
            SetStatus(L"谱面已加载",L"RPE JSON 已解析；未知字段会随原始 JSON 一起保留。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const& e){SetStatus(L"打开失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    fire_and_forget MainPage::SaveChart_Click(IInspectable const&,RoutedEventArgs const&)
    {
        auto lifetime=get_strong();if(!m_document.root)co_return;
        FileSavePicker picker;picker.SuggestedStartLocation(PickerLocationId::DocumentsLibrary);
        picker.SuggestedFileName(m_currentFile?m_currentFile.Name():L"chart.json");
        picker.FileTypeChoices().Insert(L"RPE JSON",single_threaded_vector<hstring>({L".json"}));
        auto file=co_await picker.PickSaveFileAsync();if(!file)co_return;
        try{co_await FileIO::WriteTextAsync(file,m_document.Serialize());SetStatus(L"保存完成",L"已写入编辑后的 RPE JSON。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);}
        catch(hresult_error const&e){SetStatus(L"保存失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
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
            auto files=co_await folder.GetFilesAsync();std::uint32_t copied=0;
            for(auto const& file:files){co_await file.CopyAsync(target,file.Name(),NameCollisionOption::ReplaceExisting);++copied;}
            ResourceText().Text(L"资源："+to_hstring(copied)+L" 个文件（已复制到应用本地资源目录）");
            SetStatus(L"资源导入完成",L"已导入所选文件夹的顶层文件；子目录和 ZIP 谱包暂未处理。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"资源导入失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    void MainPage::ChartCanvas_SizeChanged(IInspectable const&,SizeChangedEventArgs const&){RenderChart();}

    void MainPage::ChartCanvas_PointerPressed(IInspectable const&,Windows::UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        if(!m_document.root)return;
        auto point=args.GetCurrentPoint(ChartCanvas()).Position();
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
                double nb=Ez::PhiEdit::Uwp::ChartDocument::BeatValue(time);
                double nx=width*0.5+(note.HasKey(L"positionX")?note.GetNamedNumber(L"positionX"):0.0)*width*0.42;
                double ny=height-30.0-(height-70.0)*(nb/16.0);
                double distance=std::hypot(point.X-nx,point.Y-ny);
                if(distance<best){best=distance;foundLine=li;foundNote=ni;}
            }
        }
        if(foundNote>=0){m_selectedLine=foundLine;m_selectedNote=foundNote;SelectionText().Text(L"判定线 "+to_hstring(foundLine)+L" / 音符 "+to_hstring(foundNote));
            auto selected=m_document.NoteAt(foundLine,foundNote);
            NotePositionBox().Text(to_hstring(selected.GetNamedNumber(L"positionX")));
            NoteSizeBox().Text(to_hstring(selected.GetNamedNumber(L"size")));
            NoteAlphaBox().Text(to_hstring(selected.GetNamedNumber(L"alpha")));
            NoteSpeedBox().Text(to_hstring(selected.GetNamedNumber(L"speed")));
            NoteStartBox().Text(to_hstring(Ez::PhiEdit::Uwp::ChartDocument::BeatValue(selected.GetNamedArray(L"startTime"))));
            NoteEndBox().Text(to_hstring(Ez::PhiEdit::Uwp::ChartDocument::BeatValue(selected.GetNamedArray(L"endTime"))));
            NoteTypeBox().SelectedIndex(static_cast<int>(selected.GetNamedNumber(L"type"))-1);
            RenderChart();return;}
        PushHistory();m_document.AddNote(0,beat,px,m_noteTool,1.0);m_selectedLine=0;
        m_selectedNote=static_cast<std::int32_t>(m_document.Lines().GetAt(0).GetObject().GetNamedArray(L"notes").Size()-1);
        SelectionText().Text(L"新建 Tap · "+to_hstring(beat)+L" 拍");
        UpdateSummary();RenderChart();
    }


    void MainPage::ApplyNote_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(m_selectedLine<0||m_selectedNote<0)return;
        try{
            auto number=[](hstring const& text,double fallback){ wchar_t* end=nullptr; double v=std::wcstod(text.c_str(),&end); return end==text.c_str()?fallback:v; };
            double start=number(NoteStartBox().Text(),0),end=number(NoteEndBox().Text(),start);
            PushHistory();
            m_document.SetNoteNumber(m_selectedLine,m_selectedNote,L"positionX",number(NotePositionBox().Text(),0));
            m_document.SetNoteNumber(m_selectedLine,m_selectedNote,L"size",number(NoteSizeBox().Text(),1));
            m_document.SetNoteNumber(m_selectedLine,m_selectedNote,L"alpha",number(NoteAlphaBox().Text(),255));
            m_document.SetNoteNumber(m_selectedLine,m_selectedNote,L"speed",number(NoteSpeedBox().Text(),1));
            m_document.SetNoteNumber(m_selectedLine,m_selectedNote,L"type",NoteTypeBox().SelectedIndex()+1);
            m_document.SetNoteTime(m_selectedLine,m_selectedNote,start,end);
            UpdateSummary();RenderChart();SetStatus(L"音符属性已更新",L"已应用所选音符的类型、位置、大小、透明度、速度和时间。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"属性更新失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    void MainPage::CopyNote_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(m_selectedLine<0||m_selectedNote<0)return;
        m_noteClipboard=m_document.NoteAt(m_selectedLine,m_selectedNote).Stringify();
        SetStatus(L"已复制音符",L"音符 JSON 已复制到编辑器内部剪贴板。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
    }

    void MainPage::PasteNote_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(m_noteClipboard.empty()||m_selectedLine<0)return;
        try{
            auto lines=m_document.Lines();auto line=lines.GetAt(m_selectedLine).GetObject();
            auto notes=line.GetNamedArray(L"notes");
            auto copy=JsonValue::Parse(m_noteClipboard).GetObject();
            double start=Ez::PhiEdit::Uwp::ChartDocument::BeatValue(copy.GetNamedArray(L"startTime"))+0.25;
            double end=Ez::PhiEdit::Uwp::ChartDocument::BeatValue(copy.GetNamedArray(L"endTime"))+0.25;
            copy.Insert(L"startTime",Ez::PhiEdit::Uwp::ChartDocument::MakeTime(start));
            copy.Insert(L"endTime",Ez::PhiEdit::Uwp::ChartDocument::MakeTime(end));
            PushHistory();notes.Append(copy);line.Insert(L"notes",notes);lines.SetAt(m_selectedLine,line);m_document.root.Insert(L"judgeLineList",lines);
            m_selectedNote=static_cast<std::int32_t>(notes.Size()-1);UpdateSummary();RenderChart();
        }catch(hresult_error const&e){SetStatus(L"粘贴失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    void MainPage::AddJudgeLine_Click(IInspectable const&,RoutedEventArgs const&)
    {PushHistory();m_document.AddJudgeLine();UpdateSummary();RenderChart();SetStatus(L"判定线已添加",L"已创建包含四个基础事件层的判定线。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);}

    void MainPage::RemoveJudgeLine_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(m_selectedLine<0)return;
        PushHistory();m_document.RemoveJudgeLine(m_selectedLine);m_selectedLine=-1;m_selectedNote=-1;
        SelectionText().Text(L"无");UpdateSummary();RenderChart();
    }

    void MainPage::AddEvents_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(!m_document.root)return;
        auto line=m_selectedLine>=0?m_selectedLine:0;
        double beat=m_document.BeatAtSeconds(CurrentSeconds());
        PushHistory();
        try{
            m_document.AddNumberEvent(line,0,L"moveX",beat,beat+4,-0.2,0.2,1);
            m_document.AddNumberEvent(line,0,L"moveY",beat,beat+4,0,0.15,1);
            m_document.AddNumberEvent(line,0,L"rotate",beat,beat+4,0,15,1);
            m_document.AddNumberEvent(line,0,L"alpha",beat,beat+4,255,255,1);
            m_document.AddNumberEvent(line,0,L"speed",beat,beat+4,10,10,1);
            m_document.AddNumberEvent(line,0,L"scaleX",beat,beat+4,1,1.2,1);
            m_document.AddNumberEvent(line,0,L"scaleY",beat,beat+4,1,1.2,1);
            UpdateSummary();RenderChart();
            SetStatus(L"事件组已添加",L"已在当前拍附近创建基础与扩展数值事件示例；可继续在 JSON 中精调事件。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);
        }catch(hresult_error const&e){SetStatus(L"事件创建失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    void MainPage::AddBlockArea_Click(IInspectable const&,RoutedEventArgs const&)
    {
        double beat=m_document.root?m_document.BeatAtSeconds(CurrentSeconds()):0;
        PushHistory();m_document.AddBlockArea(beat,beat+4,-0.5,-0.5,0.5,0.5);UpdateSummary();RenderChart();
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
        try{PushHistory();m_document.AddBpm(beat,bpm);UpdateSummary();RenderChart();SetStatus(L"BPM 已添加",L"新 BPM 节点已插入并按拍数排序。",Microsoft::UI::Xaml::Controls::InfoBarSeverity::Success);}
        catch(hresult_error const&e){SetStatus(L"BPM 添加失败",e.message(),Microsoft::UI::Xaml::Controls::InfoBarSeverity::Error);}
    }

    void MainPage::DeleteNote_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(m_selectedLine<0||m_selectedNote<0)return;
        PushHistory();m_document.RemoveNote(m_selectedLine,m_selectedNote);
        m_selectedLine=-1;m_selectedNote=-1;SelectionText().Text(L"无");UpdateSummary();RenderChart();
    }
    void MainPage::Undo_Click(IInspectable const&,RoutedEventArgs const&)
    {if(m_historyIndex>0){--m_historyIndex;RestoreHistory();}}
    void MainPage::Redo_Click(IInspectable const&,RoutedEventArgs const&)
    {if(m_historyIndex+1<m_history.size()){++m_historyIndex;RestoreHistory();}}

    void MainPage::Play_Click(IInspectable const&,RoutedEventArgs const&)
    {if(m_audioPlayer){m_audioPlayer.Play();m_playbackTimer.Start();}}
    void MainPage::Stop_Click(IInspectable const&,RoutedEventArgs const&)
    {if(m_audioPlayer){m_audioPlayer.Pause();m_audioPlayer.PlaybackSession().Position(std::chrono::seconds(0));}m_playbackTimer.Stop();UpdatePlaybackPosition();}

    void MainPage::TimelineSlider_ValueChanged(IInspectable const&,Windows::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const& args)
    {
        if(m_loading)return;
        if(m_audioPlayer)m_audioPlayer.PlaybackSession().Position(std::chrono::duration_cast<Windows::Foundation::TimeSpan>(std::chrono::duration<double>(args.NewValue)));
        TimeText().Text(FormatTime(args.NewValue));RenderChart();
    }

    void MainPage::Judge_Click(IInspectable const&,RoutedEventArgs const&)
    {
        if(!m_document.root)return;
        const double seconds=CurrentSeconds();
        auto lines=m_document.Lines();double best=std::numeric_limits<double>::max();hstring result=L"没有可判定音符";
        for(std::uint32_t li=0;li<lines.Size();++li){
            auto line=lines.GetAt(li).GetObject();if(!line.HasKey(L"notes"))continue;
            auto notes=line.GetNamedArray(L"notes");
            for(std::uint32_t ni=0;ni<notes.Size();++ni){
                auto note=notes.GetAt(ni).GetObject();if(!note.HasKey(L"startTime")||!note.HasKey(L"isFake"))continue;
                if(note.GetNamedNumber(L"isFake")!=0)continue;
                auto start=note.GetNamedArray(L"startTime");
                double target=m_document.SecondsAtBeat(Ez::PhiEdit::Uwp::ChartDocument::BeatValue(start));
                double delta=std::abs(target-seconds);if(delta<best){best=delta;
                    result=delta<=0.08?L"PERFECT":delta<=0.16?L"GOOD":delta<=0.18?L"BAD":L"MISS";
                    m_selectedLine=li;m_selectedNote=ni;
                }
            }
        }
        JudgeResultText().Text(result+L" · Δt "+to_hstring(best)+L"s");RenderChart();
    }
}
#include "MainPage.g.cpp"
