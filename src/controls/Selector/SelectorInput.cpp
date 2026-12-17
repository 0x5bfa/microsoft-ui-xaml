// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Selector/Selector.h"
#include "controls/Selector/SelectorItem/SelectorItem.h"
#include "automation/AutomationProperty/AutomationProperty.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using mux::runtime::Key;

#define WINUI_XAML_FROM_SELECTORINPUT
#include "controls/Selector/Selector.cpp"
#undef WINUI_XAML_FROM_SELECTORINPUT

#define WINUI_XAML_SELECTORINPUT
#include "controls/Selector/SelectorItem/SelectorItem.cpp"
#undef WINUI_XAML_SELECTORINPUT
}
