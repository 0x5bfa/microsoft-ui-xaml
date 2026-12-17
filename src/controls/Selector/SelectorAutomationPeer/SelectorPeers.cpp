// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Selector/Selector.h"
#include "controls/Selector/SelectorAutomationPeer/SelectorAutomationPeer.h"
#include "controls/Selector/SelectorItemAutomationPeer/SelectorItemAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_FROM_SELECTORPEERS
#include "controls/Selector/Selector.cpp"
#undef WINUI_XAML_FROM_SELECTORPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Selector = Controls::Primitives::Selector;
    using SelectorImpl = Controls::Primitives::implementation::Selector;

#define WINUI_XAML_SELECTORPEERS
#include "controls/Selector/SelectorAutomationPeer/SelectorAutomationPeer.cpp"
#undef WINUI_XAML_SELECTORPEERS

#define WINUI_XAML_SELECTORPEERS
#include "controls/Selector/SelectorItemAutomationPeer/SelectorItemAutomationPeer.cpp"
#undef WINUI_XAML_SELECTORPEERS
}
