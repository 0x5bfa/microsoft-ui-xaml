// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_REPEATBUTTON)
    void RepeatButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Xaml::implementation::UIElement::node(Owner()).invoke();
    }
#else
#include "Automation.Peers.RepeatButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    RepeatButtonAutomationPeer::RepeatButtonAutomationPeer(Controls::Primitives::RepeatButton const& value) { owner = value; }

    hstring RepeatButtonAutomationPeer::GetClassNameCore() { return L"RepeatButton"; }

    RepeatButtonAutomationPeer::Object RepeatButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::Invoke ? get_strong().as<Object>() : ButtonBaseAutomationPeer::GetPatternCore(pattern);
        }
}
#endif
