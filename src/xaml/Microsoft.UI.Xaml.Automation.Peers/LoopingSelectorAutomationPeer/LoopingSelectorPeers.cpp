// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelector/LoopingSelector.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelectorItem/LoopingSelectorItem.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorAutomationPeer/LoopingSelectorAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorItemAutomationPeer/LoopingSelectorItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorItemDataAutomationPeer/LoopingSelectorItemDataAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_FROM_LOOPINGSELECTORPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelector/LoopingSelector.cpp"
#undef WINUI_XAML_FROM_LOOPINGSELECTORPEERS

#define WINUI_XAML_LOOPINGSELECTORPEERS
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelectorItem/LoopingSelectorItem.cpp"
#undef WINUI_XAML_LOOPINGSELECTORPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Selector = Controls::Primitives::LoopingSelector;
    using Row = Controls::Primitives::LoopingSelectorItem;
    using RowImpl = Controls::Primitives::implementation::LoopingSelectorItem;
    using Node = Xaml::implementation::UIElement;

#define WINUI_XAML_LOOPINGSELECTORPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorAutomationPeer/LoopingSelectorAutomationPeer.cpp"
#undef WINUI_XAML_LOOPINGSELECTORPEERS

#define WINUI_XAML_LOOPINGSELECTORPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorItemDataAutomationPeer/LoopingSelectorItemDataAutomationPeer.cpp"
#undef WINUI_XAML_LOOPINGSELECTORPEERS

#define WINUI_XAML_LOOPINGSELECTORPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/LoopingSelectorItemAutomationPeer/LoopingSelectorItemAutomationPeer.cpp"
#undef WINUI_XAML_LOOPINGSELECTORPEERS
}
