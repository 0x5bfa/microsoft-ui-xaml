// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemsControl.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ItemAutomationPeer/ItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ItemsControlAutomationPeer/ItemsControlAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_ITEMPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemsControl.cpp"
#undef WINUI_XAML_FROM_ITEMPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_ITEMPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ItemsControlAutomationPeer/ItemsControlAutomationPeer.cpp"
#undef WINUI_XAML_ITEMPEERS

#define WINUI_XAML_ITEMPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ItemAutomationPeer/ItemAutomationPeer.cpp"
#undef WINUI_XAML_ITEMPEERS
}
