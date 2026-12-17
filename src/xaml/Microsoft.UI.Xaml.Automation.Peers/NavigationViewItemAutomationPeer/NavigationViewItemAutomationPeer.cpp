// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_NAVIGATIONVIEW)
    hstring NavigationViewItemAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (!name.empty()) return name;
        if (auto item = Owner().try_as<Controls::NavigationViewItem>())
            if (auto content = item.Content()) name = mux::runtime::item_text(content);
        return name.empty() ? mux::runtime::localized_string(L"NavigationViewItemDefaultControlName", L"NavigationViewItem") : name;
    }

    AutomationPeer::Object NavigationViewItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (!Owner()) return nullptr;
        if (pattern == Pattern::SelectionItem)
            return make<SelectionItem>(Owner().as<Controls::NavigationViewItem>());
        if (pattern == Pattern::ExpandCollapse && ExpandCollapseState() != Automation::ExpandCollapseState::LeafNode)
            return get_strong().as<Object>();
        return nullptr;
    }

    Automation::ExpandCollapseState NavigationViewItemAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().as<Controls::NavigationViewItem>();
        if (!Controls::implementation::NavigationViewItem::has_children(item)) return Automation::ExpandCollapseState::LeafNode;
        return item.IsExpanded() ? Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

    void NavigationViewItemAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::NavigationViewItem>().IsExpanded(true);
    }

    void NavigationViewItemAutomationPeer::Collapse()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::NavigationViewItem>().IsExpanded(false);
    }
#else
#include "Automation.Peers.NavigationViewItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    NavigationViewItemAutomationPeer::NavigationViewItemAutomationPeer(Controls::NavigationViewItem const& value) { owner = value; }

    NavigationViewItemAutomationPeer::Type NavigationViewItemAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }
}
#endif
