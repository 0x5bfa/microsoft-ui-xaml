// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ColorPicker/ColorPicker.h"
#include <winrt/Windows.System.Threading.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace colorpicker;

    // Unpackaged hosts can apply the control before the theme dictionary
    // is available. Keep the same named parts and event wiring in both paths.
#define WINUI_XAML_FROM_COLORPICKERTEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/ColorPicker/ColorPicker.cpp"
#undef WINUI_XAML_FROM_COLORPICKERTEMPLATE
}
