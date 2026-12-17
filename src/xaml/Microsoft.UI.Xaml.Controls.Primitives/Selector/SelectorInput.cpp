// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Selector/Selector.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/SelectorItem/SelectorItem.h"
#include "xaml/Microsoft.UI.Xaml.Automation/AutomationProperty/AutomationProperty.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using mux::runtime::Key;

#define WINUI_XAML_FROM_SELECTORINPUT
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Selector/Selector.cpp"
#undef WINUI_XAML_FROM_SELECTORINPUT

#define WINUI_XAML_SELECTORINPUT
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/SelectorItem/SelectorItem.cpp"
#undef WINUI_XAML_SELECTORINPUT
}
