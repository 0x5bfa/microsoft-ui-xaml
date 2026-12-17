// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DOCUMENTPEERS)
    void HyperlinkButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Xaml::implementation::UIElement::node(Owner()).invoke();
    }
#else
#include "Automation.Peers.HyperlinkButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    HyperlinkButtonAutomationPeer::HyperlinkButtonAutomationPeer(Controls::HyperlinkButton const& value) { owner = value; }

    HyperlinkButtonAutomationPeer::Type HyperlinkButtonAutomationPeer::GetAutomationControlTypeCore() { return Type::Hyperlink; }

    HyperlinkButtonAutomationPeer::Object HyperlinkButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::Invoke ? get_strong().as<Object>() : nullptr;
        }
}
#endif
