#include "pch.h"
#include "App.xaml.h"
#include "MainPage.xaml.h"

#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>

using namespace winrt;
using namespace Windows::UI::Xaml;

namespace winrt::Ez::PhiEdit::implementation
{
    App::App()
    {
        InitializeComponent();
    }

    App::App(Windows::UI::Xaml::Application const& base)
        : AppT(base)
    {
        InitializeComponent();
    }

    hstring App::AppName() const
    {
        return L"Ez:PhiEdit";
    }

    void App::OnLaunched(
        Windows::ApplicationModel::Activation::LaunchActivatedEventArgs const&)
    {
        if (!m_window)
        {
            m_window = Window::Current();
            m_window.Content(make<MainPage>());
        }

        m_window.Activate();
    }
}

#include "App.g.cpp"
