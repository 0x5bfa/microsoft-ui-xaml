// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Pivot/Pivot.h"
#include "automation/peers/AutomationPeer/AutomationPeer.h"
#include "automation/peers/ItemAutomationPeer/ItemAutomationPeer.h"
#include "controls/ItemsControl/ItemsControlAutomationPeer/ItemsControlAutomationPeer.h"
#include "controls/Pivot/PivotAutomationPeer/PivotAutomationPeer.h"
#include "controls/Pivot/PivotItemDataAutomationPeer/PivotItemDataAutomationPeer.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_PIVOTPEERS
#include "controls/Pivot/Pivot.cpp"
#undef WINUI_XAML_FROM_PIVOTPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{

#define WINUI_XAML_PIVOTPEERS
#include "controls/Pivot/PivotAutomationPeer/PivotAutomationPeer.cpp"
#undef WINUI_XAML_PIVOTPEERS

#define WINUI_XAML_PIVOTPEERS
#include "controls/Pivot/PivotItemDataAutomationPeer/PivotItemDataAutomationPeer.cpp"
#undef WINUI_XAML_PIVOTPEERS
}
