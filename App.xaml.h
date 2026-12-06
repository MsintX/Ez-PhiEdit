#pragma once

#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Markup.h>

#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

namespace Windows = winrt::Windows;

#include "App.g.h"
#include "XamlMetaDataProvider.h"
#include "App.base.h"

namespace winrt::Ez::PhiEdit::implementation
{
    struct App : AppT2<App>
    {
        App();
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
