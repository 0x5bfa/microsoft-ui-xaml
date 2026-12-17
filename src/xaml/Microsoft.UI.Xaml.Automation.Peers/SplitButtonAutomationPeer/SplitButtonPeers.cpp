// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SplitButton/SplitButton.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/DropDownButtonAutomationPeer/DropDownButtonAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SplitButtonAutomationPeer/SplitButtonAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ToggleSplitButtonAutomationPeer/ToggleSplitButtonAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Expansion = Automation::ExpandCollapseState;
    using Split = Controls::implementation::SplitButton;

    static Expansion state(Controls::Primitives::FlyoutBase const& value)
    {
        return value && value.IsOpen() ? Expansion::Expanded : Expansion::Collapsed;
    }

    static void expand_split(Xaml::UIElement const& owner)
    {
        if (auto item = owner.try_as<Controls::SplitButton>())
        {
            if (!item.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            get_self<Split>(item)->open();
        }
    }

    static void collapse_split(Xaml::UIElement const& owner)
    {
        if (auto item = owner.try_as<Controls::SplitButton>())
            if (auto value = item.Flyout()) value.Hide();
    }

    static Expansion split_state(Xaml::UIElement const& owner)
    {
        auto item = owner.try_as<Controls::SplitButton>();
        return item ? state(item.Flyout()) : Expansion::Collapsed;
    }

#define WINUI_XAML_SPLITBUTTONPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/DropDownButtonAutomationPeer/DropDownButtonAutomationPeer.cpp"
#undef WINUI_XAML_SPLITBUTTONPEERS

#define WINUI_XAML_SPLITBUTTONPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SplitButtonAutomationPeer/SplitButtonAutomationPeer.cpp"
#undef WINUI_XAML_SPLITBUTTONPEERS

#define WINUI_XAML_SPLITBUTTONPEERS
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ToggleSplitButtonAutomationPeer/ToggleSplitButtonAutomationPeer.cpp"
#undef WINUI_XAML_SPLITBUTTONPEERS
}
