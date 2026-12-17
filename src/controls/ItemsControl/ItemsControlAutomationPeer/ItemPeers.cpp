// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ItemsControl/ItemsControl.h"
#include "automation/peers/AutomationPeer/AutomationPeer.h"
#include "automation/peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "automation/peers/ItemAutomationPeer/ItemAutomationPeer.h"
#include "controls/ItemsControl/ItemsControlAutomationPeer/ItemsControlAutomationPeer.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
#define WINUI_XAML_FROM_ITEMPEERS
#include "controls/ItemsControl/ItemsControl.cpp"
#undef WINUI_XAML_FROM_ITEMPEERS
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_ITEMPEERS
#include "controls/ItemsControl/ItemsControlAutomationPeer/ItemsControlAutomationPeer.cpp"
#undef WINUI_XAML_ITEMPEERS

#define WINUI_XAML_ITEMPEERS
#include "automation/peers/ItemAutomationPeer/ItemAutomationPeer.cpp"
#undef WINUI_XAML_ITEMPEERS
}
