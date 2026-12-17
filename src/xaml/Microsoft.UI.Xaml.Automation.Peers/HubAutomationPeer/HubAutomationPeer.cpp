// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_HUB)
    hstring HubAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty())
            if (auto hub = Owner().try_as<Controls::Hub>()) name = unbox_value_or<hstring>(hub.Header(), L"");
        return name;
    }

    PeersList HubAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        if (auto hub = Owner().try_as<Controls::Hub>())
        {
            auto control = get_self<Controls::implementation::Hub>(hub);
            AppendChildPeers(control->GetTemplateChild(L"HeaderHost").try_as<Xaml::UIElement>(), result);
            AppendChildPeers(control->GetTemplateChild(L"Panel").try_as<Xaml::UIElement>(), result);
        }
        return result;
    }

    AutomationPeer::Object HubAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Scroll)
        {
            if (auto hub = Owner().try_as<Controls::Hub>())
            {
                auto control = get_self<Controls::implementation::Hub>(hub);
                if (auto viewer = control->GetTemplateChild(L"ScrollViewer").try_as<Controls::ScrollViewer>())
                    if (auto scroll = CreatePeerForElement(viewer))
                        if (auto provider = scroll.try_as<Automation::Provider::IScrollProvider>())
                        {
                            scroll.EventsSource(get_strong().as<Peer>());
                            return provider;
                        }
            }
            return nullptr;
        }
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }
#else
#include "Automation.Peers.HubAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    HubAutomationPeer::HubAutomationPeer(Controls::Hub const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    HubAutomationPeer::Type HubAutomationPeer::GetAutomationControlTypeCore() { return Type::Group; }

    hstring HubAutomationPeer::GetClassNameCore() { return L"Hub"; }
}
#endif
