// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TOGGLEBUTTON)
    AutomationPeer::Object ToggleButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        return pattern == Pattern::Toggle ? get_strong().as<Object>() : nullptr;
    }

    Automation::ToggleState ToggleButtonAutomationPeer::ToggleState()
    {
        auto checked = Owner().as<Controls::Primitives::ToggleButton>().IsChecked();
        return !checked ? Automation::ToggleState::Indeterminate :
            checked.Value() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void ToggleButtonAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }
#else
#include "Automation.Peers.ToggleButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ToggleButtonAutomationPeer::ToggleButtonAutomationPeer(Controls::Primitives::ToggleButton const& value) { owner = value; }
}
#endif
