// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Slider/Slider.h"
#include "controls/Slider/TickBar/TickBar.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_SLIDERTEMPLATE
#include "controls/Slider/Slider.cpp"
#undef WINUI_XAML_FROM_SLIDERTEMPLATE
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_SLIDERTEMPLATE
#include "controls/Slider/TickBar/TickBar.cpp"
#undef WINUI_XAML_SLIDERTEMPLATE
}
