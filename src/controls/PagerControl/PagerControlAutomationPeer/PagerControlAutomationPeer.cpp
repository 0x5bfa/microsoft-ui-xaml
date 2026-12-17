// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PAGERCONTROL)
    com_array<AutomationPeer::Provider> PagerControlAutomationPeer::GetSelection()
    {
        if (auto pager = Owner().try_as<Controls::PagerControl>())
            if (auto item = get_self<Controls::implementation::PagerControl>(pager)->GetSelectedItem())
                if (auto current = CreatePeerForElement(item)) return { ProviderFromPeer(current) };
        return {};
    }
#else
#include "Automation.Peers.PagerControlAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    PagerControlAutomationPeer::PagerControlAutomationPeer(Controls::PagerControl const& value) { owner = value; }

    PagerControlAutomationPeer::Type PagerControlAutomationPeer::GetAutomationControlTypeCore() { return Type::Menu; }

    hstring PagerControlAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::PagerControl>()); }

    PagerControlAutomationPeer::Object PagerControlAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            if (pattern == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

    bool PagerControlAutomationPeer::CanSelectMultiple() { return false; }

    bool PagerControlAutomationPeer::IsSelectionRequired() { return true; }
}
#endif
