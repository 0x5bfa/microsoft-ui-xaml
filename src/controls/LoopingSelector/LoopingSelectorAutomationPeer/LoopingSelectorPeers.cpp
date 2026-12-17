// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/LoopingSelector/LoopingSelector.h"
#include "controls/LoopingSelector/LoopingSelectorItem/LoopingSelectorItem.h"
#include "automation/peers/AutomationPeer/AutomationPeer.h"
#include "automation/peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "controls/LoopingSelector/LoopingSelectorAutomationPeer/LoopingSelectorAutomationPeer.h"
#include "controls/LoopingSelector/LoopingSelectorItemAutomationPeer/LoopingSelectorItemAutomationPeer.h"
#include "controls/LoopingSelector/LoopingSelectorItemDataAutomationPeer/LoopingSelectorItemDataAutomationPeer.h"
#include "framework/UIElement/UIElement.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_FROM_LOOPINGSELECTORPEERS
#include "controls/LoopingSelector/LoopingSelector.cpp"
#undef WINUI_XAML_FROM_LOOPINGSELECTORPEERS

#define WINUI_XAML_LOOPINGSELECTORPEERS
#include "controls/LoopingSelector/LoopingSelectorItem/LoopingSelectorItem.cpp"
#undef WINUI_XAML_LOOPINGSELECTORPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Selector = Controls::Primitives::LoopingSelector;
    using Row = Controls::Primitives::LoopingSelectorItem;
    using RowImpl = Controls::Primitives::implementation::LoopingSelectorItem;
    using Node = Xaml::implementation::UIElement;

#define WINUI_XAML_LOOPINGSELECTORPEERS
#include "controls/LoopingSelector/LoopingSelectorAutomationPeer/LoopingSelectorAutomationPeer.cpp"
#undef WINUI_XAML_LOOPINGSELECTORPEERS

#define WINUI_XAML_LOOPINGSELECTORPEERS
#include "controls/LoopingSelector/LoopingSelectorItemDataAutomationPeer/LoopingSelectorItemDataAutomationPeer.cpp"
#undef WINUI_XAML_LOOPINGSELECTORPEERS

#define WINUI_XAML_LOOPINGSELECTORPEERS
#include "controls/LoopingSelector/LoopingSelectorItemAutomationPeer/LoopingSelectorItemAutomationPeer.cpp"
#undef WINUI_XAML_LOOPINGSELECTORPEERS
}
