// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_BUTTON)
    AutomationPeer::Object ButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        return pattern == Pattern::Invoke ? get_strong().as<Object>() : nullptr;
    }

    void ButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }
#else
#include "Automation.Peers.ButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ButtonAutomationPeer::ButtonAutomationPeer(Controls::Button const& value) { owner = value; }
}
#endif
