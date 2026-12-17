// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SLIDER)
    collections::IVector<SliderAutomationPeer::Peer> SliderAutomationPeer::GetChildrenCore()
    {
        using Node = Xaml::implementation::UIElement;
        auto result = single_threaded_vector<Peer>();
        auto slider = Owner().try_as<Controls::Slider>();
        if (!slider) return result;
        auto control = get_self<Controls::implementation::Slider>(slider);
        auto horizontal = control->GetTemplateChild(L"HorizontalTemplate").try_as<Xaml::UIElement>();
        auto vertical = control->GetTemplateChild(L"VerticalTemplate").try_as<Xaml::UIElement>();
        // Only the active track and its thumb belong in the automation tree.
        auto append = [&](auto&& visit, Xaml::UIElement const& parent) -> void
        {
            for (auto const& child : Node::node(parent).children())
            {
                if ((child == horizontal || child == vertical) && child.Visibility() != Xaml::Visibility::Visible) continue;
                if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(child)) result.Append(peer);
                else visit(visit, child);
            }
        };
        append(append, slider);
        return result;
    }
#else
#include "Automation.Peers.SliderAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    SliderAutomationPeer::SliderAutomationPeer(Controls::Slider const& value) { owner = value; }

    hstring SliderAutomationPeer::GetClassNameCore() { return L"Slider"; }

    SliderAutomationPeer::Type SliderAutomationPeer::GetAutomationControlTypeCore() { return Type::Slider; }

    SliderAutomationPeer::Point SliderAutomationPeer::GetClickablePointCore() { return { NAN, NAN }; }

    Peers::AutomationOrientation SliderAutomationPeer::GetOrientationCore()
    {
            return Range().as<Controls::Slider>().Orientation() == Controls::Orientation::Horizontal ?
                Peers::AutomationOrientation::Horizontal : Peers::AutomationOrientation::Vertical;
        }
}
#endif
