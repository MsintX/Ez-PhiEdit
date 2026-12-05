#include <Windows.h>
#include <winrt/Windows.UI.Xaml.h>

#include "App.xaml.h"

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);

    winrt::Windows::UI::Xaml::Application::Start([](auto&&)
    {
        winrt::make<winrt::Ez::PhiEdit::implementation::App>();
    });

    return 0;
}
