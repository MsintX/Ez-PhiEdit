#pragma once
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif
#include "Core/UwpChartDocument.h"
#include "Core/UwpResourcePackage.h"
#include "Core/UwpChartPackage.h"
#include "Core/UwpRpeModelParser.h"
#include "Core/OfficialConverter.h"
#include "Core/UwpOfficialChartParser.h"
#include "Core/UwpRpeChartSerializer.h"
#include "Core/Judgement.h"
#include "Core/EditorOperations.h"
#include "Core/UwpBlockAreaGeometry.h"
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Media.Playback.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Markup.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.Media.Animation.h>
#include <winrt/Windows.UI.Xaml.h>
#include <vector>
#include <cstdint>
namespace Windows = winrt::Windows;

#include "MainPage.g.h"
#include "MainPage.xaml.g.h"

namespace winrt::Ez::PhiEdit::implementation
{
    struct MainPage : MainPageT<MainPage>
    {
        MainPage();
        std::int32_t SelectedNoteCount() const;
        winrt::fire_and_forget ImportZip_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        winrt::fire_and_forget ConvertOfficial_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        winrt::fire_and_forget OpenChart_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        winrt::fire_and_forget SaveChart_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        winrt::fire_and_forget OpenAudio_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        winrt::fire_and_forget ImportResources_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void Undo_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void Redo_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void DeleteNote_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void ApplyNote_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void CopyNote_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void PasteNote_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void AddJudgeLine_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void RemoveJudgeLine_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void AddEvents_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void AddBlockArea_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void ValidateChart_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void AddBpm_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void Play_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void Stop_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void Preview_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void ChartCanvas_PointerMoved(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::Input::PointerRoutedEventArgs const&);
        void ChartCanvas_PointerReleased(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::Input::PointerRoutedEventArgs const&);
        bool IsFingerTouchingBlockArea(Windows::Foundation::Point const&);
        void Judge_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void AutoPlay_Click(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::RoutedEventArgs const&);
        void TimelineSlider_ValueChanged(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::Controls::Primitives::RangeBaseValueChangedEventArgs const&);
        void ChartCanvas_PointerPressed(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::Input::PointerRoutedEventArgs const&);
        void ChartCanvas_SizeChanged(Windows::Foundation::IInspectable const&, Windows::UI::Xaml::SizeChangedEventArgs const&);
    private:
        Windows::Storage::StorageFile m_currentFile{nullptr};
        Windows::Storage::StorageFolder m_packageFolder{nullptr};
        ::Ez::PhiEdit::Uwp::ChartPackage m_chartPackage;
        ::Ez::PhiEdit::Core::Chart m_coreChart;
        std::vector<winrt::hstring> m_modelErrors;
        Windows::UI::Xaml::Media::ImageBrush m_backgroundBrush{nullptr};
        Windows::Media::Playback::MediaPlayer m_audioPlayer{nullptr};
        Windows::UI::Xaml::DispatcherTimer m_playbackTimer;
        ::Ez::PhiEdit::Uwp::ChartDocument m_document;
        ::Ez::PhiEdit::Uwp::ResourcePackage m_resources;
        std::vector<winrt::hstring> m_history;
        std::size_t m_historyIndex{0};
        std::int32_t m_selectedLine{-1}, m_selectedNote{-1};
        bool m_loading{false};
        std::int32_t m_noteTool{1};
        winrt::hstring m_noteClipboard{};
        ::Ez::PhiEdit::Core::JudgementEngine m_judgement;
        ::Ez::PhiEdit::Core::MultiSelection m_multiSelection;
        ::Ez::PhiEdit::Core::RelativeClipboard m_multiClipboard;
        bool m_autoPlay{false};
        bool m_previewMode{false},m_pointerDown{false},m_fingerGlitched{false};
        Windows::Foundation::Point m_lastPointer{};
        void SetDocument(::Ez::PhiEdit::Uwp::ChartDocument const&);
        void UpdateSummary();
        void RenderChart();
        void PushHistory();
        void RestoreHistory();
        void UpdatePlaybackPosition();
        void SetStatus(winrt::hstring const&, winrt::hstring const&, Microsoft::UI::Xaml::Controls::InfoBarSeverity);
        double CurrentSeconds();
    };
}
namespace winrt::Ez::PhiEdit::factory_implementation
{
    struct MainPage : MainPageT<MainPage, implementation::MainPage> {};
}
