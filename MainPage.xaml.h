#pragma once

#include "MainPage.g.h"

namespace winrt::Ez::PhiEdit::implementation
{
    struct MainPage : MainPageT<MainPage>
    {
        MainPage();
    };
}

namespace winrt::Ez::PhiEdit::factory_implementation
{
    struct MainPage : MainPageT<MainPage, implementation::MainPage>
    {
    };
}
