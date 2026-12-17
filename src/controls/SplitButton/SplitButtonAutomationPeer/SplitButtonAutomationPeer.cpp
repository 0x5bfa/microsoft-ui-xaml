// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SPLITBUTTONPEERS)
    AutomationPeer::Object SplitButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ExpandCollapse || pattern == Pattern::Invoke) return get_strong().as<Object>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    Expansion SplitButtonAutomationPeer::ExpandCollapseState() { return split_state(Owner()); }
    void SplitButtonAutomationPeer::Expand() { expand_split(Owner()); }
    void SplitButtonAutomationPeer::Collapse() { collapse_split(Owner()); }

    void SplitButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Xaml::implementation::UIElement::node(Owner()).invoke();
    }
#else
#include "Automation.Peers.SplitButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    SplitButtonAutomationPeer::SplitButtonAutomationPeer(Controls::SplitButton const& value) { owner = value; }

    SplitButtonAutomationPeer::Type SplitButtonAutomationPeer::GetAutomationControlTypeCore() { return Type::SplitButton; }

    hstring SplitButtonAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::SplitButton>()); }
}
#endif
