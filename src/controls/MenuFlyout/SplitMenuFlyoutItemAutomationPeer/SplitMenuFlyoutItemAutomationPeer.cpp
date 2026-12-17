// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_MENUFLYOUTPEERS)
    hstring SplitMenuFlyoutItemAutomationPeer::GetNameCore()
    {
        return item_name(Owner(), FrameworkElementAutomationPeer::GetNameCore());
    }

    hstring SplitMenuFlyoutItemAutomationPeer::GetAcceleratorKeyCore()
    {
        return accelerator(Owner(), FrameworkElementAutomationPeer::GetAcceleratorKeyCore());
    }

    int32_t SplitMenuFlyoutItemAutomationPeer::GetPositionInSetCore() { return menu_index(Owner(), true); }
    int32_t SplitMenuFlyoutItemAutomationPeer::GetSizeOfSetCore() { return menu_index(Owner(), false); }

    SplitMenuFlyoutItemAutomationPeer::Peer SplitMenuFlyoutItemAutomationPeer::primary_peer()
    {
        if (auto item = Owner().try_as<Controls::SplitMenuFlyoutItem>())
            if (auto button = get_self<SplitItem>(item)->primary_button()) return CreatePeerForElement(button);
        return nullptr;
    }

    bool SplitMenuFlyoutItemAutomationPeer::HasKeyboardFocusCore()
    {
        auto button = primary_peer();
        return button && button.HasKeyboardFocus();
    }

    bool SplitMenuFlyoutItemAutomationPeer::IsKeyboardFocusableCore()
    {
        auto button = primary_peer();
        return button && button.IsKeyboardFocusable();
    }

    SplitMenuFlyoutItemAutomationPeer::Peer SplitMenuFlyoutItemAutomationPeer::GetPeerFromPointCore(Point const& point)
    {
        if (auto button = primary_peer())
        {
            button.SetFocus();
            return button;
        }
        return FrameworkElementAutomationPeer::GetPeerFromPointCore(point);
    }

    SplitMenuFlyoutItemAutomationPeer::Rect SplitMenuFlyoutItemAutomationPeer::GetBoundingRectangleCore()
    {
        if (auto button = primary_peer()) return button.GetBoundingRectangle();
        return FrameworkElementAutomationPeer::GetBoundingRectangleCore();
    }

    collections::IVector<SplitMenuFlyoutItemAutomationPeer::Peer> SplitMenuFlyoutItemAutomationPeer::GetChildrenCore()
    {
        auto children = single_threaded_vector<Peer>();
        auto primary = primary_peer();
        for (auto const& child : FrameworkElementAutomationPeer::GetChildrenCore())
            if (child != primary) children.Append(child);
        return children;
    }

    void SplitMenuFlyoutItemAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }

    void SplitMenuFlyoutItemAutomationPeer::Expand()
    {
        if (auto item = Owner().try_as<Controls::SplitMenuFlyoutItem>()) get_self<SplitItem>(item)->expand();
    }

    void SplitMenuFlyoutItemAutomationPeer::Collapse()
    {
        if (auto item = Owner().try_as<Controls::SplitMenuFlyoutItem>()) get_self<SplitItem>(item)->collapse();
    }

    Automation::ExpandCollapseState SplitMenuFlyoutItemAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().try_as<Controls::SplitMenuFlyoutItem>();
        return item && get_self<SplitItem>(item)->expanded() ?
            Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }
#else
#include "Automation.Peers.SplitMenuFlyoutItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    SplitMenuFlyoutItemAutomationPeer::SplitMenuFlyoutItemAutomationPeer(Controls::SplitMenuFlyoutItem const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    SplitMenuFlyoutItemAutomationPeer::Type SplitMenuFlyoutItemAutomationPeer::GetAutomationControlTypeCore() { return Type::MenuItem; }

    hstring SplitMenuFlyoutItemAutomationPeer::GetClassNameCore() { return L"SplitMenuFlyoutItem"; }

    SplitMenuFlyoutItemAutomationPeer::Object SplitMenuFlyoutItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::Invoke || pattern == Pattern::ExpandCollapse ?
                get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
}
#endif
