// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PIPSPAGER)
    com_array<AutomationPeer::Provider> PipsPagerAutomationPeer::GetSelection()
    {
        if (auto pager = Owner().try_as<Controls::PipsPager>())
            if (auto item = get_self<Controls::implementation::PipsPager>(pager)->GetSelectedItem())
                if (auto current = CreatePeerForElement(item)) return { ProviderFromPeer(current) };
        return {};
    }
#else
#include "Automation.Peers.PipsPagerAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    PipsPagerAutomationPeer::PipsPagerAutomationPeer(Controls::PipsPager const& value) { owner = value; }

    PipsPagerAutomationPeer::Type PipsPagerAutomationPeer::GetAutomationControlTypeCore() { return Type::Menu; }

    hstring PipsPagerAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::PipsPager>()); }

    PipsPagerAutomationPeer::Object PipsPagerAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            if (pattern == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

    bool PipsPagerAutomationPeer::CanSelectMultiple() { return false; }

    bool PipsPagerAutomationPeer::IsSelectionRequired() { return true; }
}
#endif
