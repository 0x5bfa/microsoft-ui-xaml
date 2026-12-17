// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Pivot/Pivot.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ItemAutomationPeer/ItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ItemsControlAutomationPeer/ItemsControlAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PivotAutomationPeer/PivotAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PivotItemDataAutomationPeer/PivotItemDataAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_PIVOTPEERS
#include "xaml/Microsoft.UI.Xaml.Controls/Pivot/Pivot.cpp"
#undef WINUI_XAML_FROM_PIVOTPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{

#define WINUI_XAML_PIVOTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PivotAutomationPeer/PivotAutomationPeer.cpp"
#undef WINUI_XAML_PIVOTPEERS

#define WINUI_XAML_PIVOTPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/PivotItemDataAutomationPeer/PivotItemDataAutomationPeer.cpp"
#undef WINUI_XAML_PIVOTPEERS
}
