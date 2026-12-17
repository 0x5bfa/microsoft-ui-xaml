// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SPLITBUTTONPEERS)
    AutomationPeer::Object DropDownButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ExpandCollapse) return get_strong().as<Object>();
        return ButtonAutomationPeer::GetPatternCore(pattern);
    }

    Expansion DropDownButtonAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().try_as<Controls::DropDownButton>();
        return item ? state(item.Flyout()) : Expansion::Collapsed;
    }

    void DropDownButtonAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        auto item = Owner().as<Controls::DropDownButton>();
        if (auto value = item.Flyout()) value.ShowAt(item);
    }

    void DropDownButtonAutomationPeer::Collapse()
    {
        if (auto item = Owner().try_as<Controls::DropDownButton>())
            if (auto value = item.Flyout()) value.Hide();
    }
#else
#include "Automation.Peers.DropDownButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    DropDownButtonAutomationPeer::DropDownButtonAutomationPeer(Controls::DropDownButton const& value) : Base(value.as<Controls::Button>()) {}

    hstring DropDownButtonAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::DropDownButton>()); }
}
#endif
