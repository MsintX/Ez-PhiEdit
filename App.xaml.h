#pragma once

#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>

#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

namespace Windows = winrt::Windows;

#include "App.g.h"
#include "App.xaml.g.h"

namespace winrt::Ez::PhiEdit::implementation
{
    struct App : AppT<App>
    {
        App();
        App(winrt::Windows::UI::Xaml::Application const& base);
        winrt::hstring AppName() const;

        void OnLaunched(
            winrt::Windows::ApplicationModel::Activation::LaunchActivatedEventArgs const& args);

    private:
        winrt::Windows::UI::Xaml::Window m_window{ nullptr };
    };
}

namespace winrt::Ez::PhiEdit::factory_implementation
{
    struct App : AppT<App, implementation::App>
    {
    };
}
