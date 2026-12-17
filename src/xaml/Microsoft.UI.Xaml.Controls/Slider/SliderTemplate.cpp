// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Slider/Slider.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/TickBar/TickBar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_SLIDERTEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/Slider/Slider.cpp"
#undef WINUI_XAML_FROM_SLIDERTEMPLATE
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_SLIDERTEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/TickBar/TickBar.cpp"
#undef WINUI_XAML_SLIDERTEMPLATE
}
