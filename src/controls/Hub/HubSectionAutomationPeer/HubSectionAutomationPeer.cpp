// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_HUB)
    hstring HubSectionAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty())
            if (auto section = Owner().try_as<Controls::HubSection>()) name = unbox_value_or<hstring>(section.Header(), L"");
        return name;
    }

    PeersList HubSectionAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        if (auto section = Owner().try_as<Controls::HubSection>())
        {
            auto control = get_self<Controls::implementation::HubSection>(section);
            if (section.IsHeaderInteractive())
            {
                for (auto name : { L"HeaderButton", L"SeeMoreButton" })
                    if (auto button = control->GetTemplateChild(name).try_as<Controls::Button>())
                        if (auto child = CreatePeerForElement(button)) result.Append(child);
            }
            else AppendChildPeers(control->GetTemplateChild(L"HeaderButton").try_as<Xaml::UIElement>(), result);
            AppendChildPeers(control->GetTemplateChild(L"ContentPresenter").try_as<Xaml::UIElement>(), result);
        }
        return result;
    }

    AutomationPeer::Object HubSectionAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ScrollItem) return get_strong().as<Automation::Provider::IScrollItemProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    void HubSectionAutomationPeer::ScrollIntoView()
    {
        if (auto section = Owner().try_as<Controls::HubSection>())
            if (auto hub = get_self<Controls::implementation::HubSection>(section)->ParentHub())
                hub.ScrollToSection(section);
    }
#else
#include "Automation.Peers.HubSectionAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    HubSectionAutomationPeer::HubSectionAutomationPeer(Controls::HubSection const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    HubSectionAutomationPeer::Type HubSectionAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    hstring HubSectionAutomationPeer::GetClassNameCore() { return L"HubSection"; }
}
#endif
