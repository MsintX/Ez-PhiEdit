#pragma once

#include "MainPage.g.h"
#include <winrt/Windows.Storage.h>

namespace winrt::Ez::PhiEdit::implementation
{
    struct MainPage : MainPageT<MainPage>
    {
        MainPage();

        winrt::fire_and_forget OpenChart_Click(
            Windows::Foundation::IInspectable const& sender,
            Windows::UI::Xaml::RoutedEventArgs const& args);

        winrt::fire_and_forget SaveChart_Click(
            Windows::Foundation::IInspectable const& sender,
            Windows::UI::Xaml::RoutedEventArgs const& args);

    private:
        Windows::Storage::StorageFile m_currentFile{ nullptr };
        winrt::hstring m_chartJson;
        void UpdateChartSummary(
            winrt::Windows::Data::Json::JsonObject const& root,
            winrt::hstring const& fileName);
    };
}

namespace winrt::Ez::PhiEdit::factory_implementation
{
    struct MainPage : MainPageT<MainPage, implementation::MainPage>
    {
    };
}
