// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SPLITBUTTONPEERS)
    AutomationPeer::Object ToggleSplitButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ExpandCollapse || pattern == Pattern::Toggle) return get_strong().as<Object>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    Expansion ToggleSplitButtonAutomationPeer::ExpandCollapseState() { return split_state(Owner()); }
    void ToggleSplitButtonAutomationPeer::Expand() { expand_split(Owner()); }
    void ToggleSplitButtonAutomationPeer::Collapse() { collapse_split(Owner()); }

    Automation::ToggleState ToggleSplitButtonAutomationPeer::ToggleState()
    {
        auto item = Owner().try_as<Controls::ToggleSplitButton>();
        return item && item.IsChecked() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void ToggleSplitButtonAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        auto item = Owner().as<Controls::ToggleSplitButton>();
        item.IsChecked(!item.IsChecked());
    }
#else
#include "Automation.Peers.ToggleSplitButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ToggleSplitButtonAutomationPeer::ToggleSplitButtonAutomationPeer(Controls::ToggleSplitButton const& value) { owner = value; }

    ToggleSplitButtonAutomationPeer::Type ToggleSplitButtonAutomationPeer::GetAutomationControlTypeCore() { return Type::SplitButton; }

    hstring ToggleSplitButtonAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::ToggleSplitButton>()); }
}
#endif
