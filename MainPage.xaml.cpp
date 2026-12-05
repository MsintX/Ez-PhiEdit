#include "MainPage.xaml.h"

#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Media.Core.h>
#include <winrt/Windows.Media.Playback.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <string>

using namespace winrt;
using namespace Windows::Data::Json;
using namespace Windows::Storage;
using namespace Windows::Storage::Pickers;
using namespace Windows::UI::Xaml;

namespace
{
    hstring ReadString(JsonObject const& object, wchar_t const* key, wchar_t const* fallback)
    {
        if (!object.HasKey(key)) return hstring{ fallback };
        auto value = object.GetNamedValue(key);
        if (value.ValueType() != JsonValueType::String) return hstring{ fallback };
        return value.GetString();
    }

    hstring ReadNumber(JsonObject const& object, wchar_t const* key, wchar_t const* fallback)
    {
        if (!object.HasKey(key)) return hstring{ fallback };
        auto value = object.GetNamedValue(key);
        if (value.ValueType() != JsonValueType::Number) return hstring{ fallback };
        return to_hstring(value.GetNumber());
    }

    hstring ReadArrayCount(JsonObject const& object, wchar_t const* key)
    {
        if (!object.HasKey(key)) return L"0";
        auto value = object.GetNamedValue(key);
        if (value.ValueType() != JsonValueType::Array) return L"0";
        return to_hstring(value.GetArray().Size());
    }
}

namespace winrt::Ez::PhiEdit::implementation
{
    MainPage::MainPage()
    {
        InitializeComponent();
    }

    void MainPage::UpdateChartSummary(JsonObject const& root, hstring const& fileName)
    {
        JsonObject meta{ nullptr };
        if (root.HasKey(L"META") &&
            root.GetNamedValue(L"META").ValueType() == JsonValueType::Object)
        {
            meta = root.GetNamedObject(L"META");
        }

        auto name = ReadString(meta, L"name", L"unknown");
        auto charter = ReadString(meta, L"charter", L"unknown");
        auto composer = ReadString(meta, L"composer", L"unknown");
        auto level = ReadString(meta, L"level", L"SP Lv.?");
        auto bpmCount = ReadArrayCount(root, L"BPMList");
        auto lineCount = ReadArrayCount(root, L"judgeLineList");
        auto blockAreaCount = ReadArrayCount(root, L"blockAreaList");

        ChartInfoBar().Title(L"已加载谱面：" + name);
        ChartInfoBar().Message(
            L"文件：" + fileName +
            L"\n谱师：" + charter +
            L"    曲师：" + composer +
            L"    难度：" + level +
            L"\nBPM：" + bpmCount +
            L"    判定线：" + lineCount +
            L"    噪域：" + blockAreaCount +
            L"\n当前版本先完成原始 RPE JSON 的读取与无损保存；模型反序列化和画布编辑正在迁移。");
        ChartInfoBar().Severity(InfoBarSeverity::Success);
        ChartInfoBar().IsOpen(true);
        SaveButton().IsEnabled(true);
    }

    fire_and_forget MainPage::OpenChart_Click(
        IInspectable const&, RoutedEventArgs const&)
    {
        auto lifetime = get_strong();

        FileOpenPicker picker;
        picker.SuggestedStartLocation(PickerLocationId::DocumentsLibrary);
        picker.FileTypeFilter().Append(L".json");
        picker.FileTypeFilter().Append(L".rpe");

        auto file = co_await picker.PickSingleFileAsync();
        if (!file) co_return;

        try
        {
            auto content = co_await FileIO::ReadTextAsync(file);
            auto root = JsonObject::Parse(content);
            if (!root.HasKey(L"judgeLineList") || !root.HasKey(L"BPMList"))
            {
                throw hresult_invalid_argument(L"文件缺少 RPE 谱面的 BPMList 或 judgeLineList。");
            }

            m_currentFile = file;
            m_chartJson = content;
            UpdateChartSummary(root, file.Name());
        }
        catch (hresult_error const& error)
        {
            ChartInfoBar().Title(L"无法打开谱面");
            ChartInfoBar().Message(error.message());
            ChartInfoBar().Severity(InfoBarSeverity::Error);
            ChartInfoBar().IsOpen(true);
            SaveButton().IsEnabled(false);
        }
    }

    fire_and_forget MainPage::OpenAudio_Click(
        IInspectable const&, RoutedEventArgs const&)
    {
        auto lifetime = get_strong();
        FileOpenPicker picker;
        picker.SuggestedStartLocation(PickerLocationId::MusicLibrary);
        for (auto const& extension : { L".mp3", L".wav", L".m4a", L".aac", L".flac", L".ogg" })
        {
            picker.FileTypeFilter().Append(extension);
        }

        auto file = co_await picker.PickSingleFileAsync();
        if (!file) co_return;

        try
        {
            m_audioFile = file;
            m_audioPlayer = Windows::Media::Playback::MediaPlayer();
            m_audioPlayer.AutoPlay(false);
            m_audioPlayer.Source(Windows::Media::Core::MediaSource::CreateFromStorageFile(file));
            AudioPlayerElement().SetMediaPlayer(m_audioPlayer);
            ChartInfoBar().Title(L"音乐已加载");
            ChartInfoBar().Message(L"已加载音频文件：" + file.Name() + L"。当前为独立试听，尚未与谱面偏移和时间轴同步。");
            ChartInfoBar().Severity(InfoBarSeverity::Informational);
            ChartInfoBar().IsOpen(true);
        }
        catch (hresult_error const& error)
        {
            ChartInfoBar().Title(L"无法加载音乐");
            ChartInfoBar().Message(error.message());
            ChartInfoBar().Severity(InfoBarSeverity::Error);
            ChartInfoBar().IsOpen(true);
        }
    }

    fire_and_forget MainPage::SaveChart_Click(
        IInspectable const&, RoutedEventArgs const&)
    {
        auto lifetime = get_strong();
        if (m_chartJson.empty()) co_return;

        FileSavePicker picker;
        picker.SuggestedStartLocation(PickerLocationId::DocumentsLibrary);
        picker.SuggestedFileName(m_currentFile ? m_currentFile.Name() : L"chart.json");
        picker.FileTypeChoices().Insert(
            L"RPE JSON",
            single_threaded_vector<hstring>({ L".json" }));

        auto file = co_await picker.PickSaveFileAsync();
        if (!file) co_return;

        try
        {
            co_await FileIO::WriteTextAsync(file, m_chartJson);
            ChartInfoBar().Title(L"谱面已保存");
            ChartInfoBar().Message(L"已将原始 RPE JSON 保存到：" + file.Path());
            ChartInfoBar().Severity(InfoBarSeverity::Success);
            ChartInfoBar().IsOpen(true);
        }
        catch (hresult_error const& error)
        {
            ChartInfoBar().Title(L"保存失败");
            ChartInfoBar().Message(error.message());
            ChartInfoBar().Severity(InfoBarSeverity::Error);
            ChartInfoBar().IsOpen(true);
        }
    }
}

#include "MainPage.g.cpp"
