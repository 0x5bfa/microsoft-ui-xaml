// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COMBOBOXPEERS)
    Controls::ComboBox ComboBoxItemDataAutomationPeer::closed_parent()
    {
        auto peer = ItemsControlAutomationPeer();
        auto value = peer ? peer.Owner().try_as<Controls::ComboBox>() : nullptr;
        return value && !value.IsDropDownOpen() ? value : nullptr;
    }

    bool ComboBoxItemDataAutomationPeer::IsOffscreenCore()
    {
        if (auto combo = closed_parent()) return !mux::runtime::same_item(combo.SelectedItem(), Item());
        return SelectorItemAutomationPeer::IsOffscreenCore();
    }

    AutomationPeer::Rect ComboBoxItemDataAutomationPeer::GetBoundingRectangleCore()
    {
        if (auto combo = closed_parent())
        {
            if (mux::runtime::same_item(combo.SelectedItem(), Item()))
                if (auto label = get_self<ComboImpl>(combo)->presenter())
                    return Xaml::implementation::UIElement::node(label).absolute();
            return {};
        }
        return SelectorItemAutomationPeer::GetBoundingRectangleCore();
    }

    collections::IVector<AutomationPeer::Peer> ComboBoxItemDataAutomationPeer::GetChildrenCore()
    {
        if (auto combo = closed_parent(); combo && mux::runtime::same_item(combo.SelectedItem(), Item()))
            if (auto label = get_self<ComboImpl>(combo)->presenter())
                return Peers::FrameworkElementAutomationPeer(label).GetChildren();
        return SelectorItemAutomationPeer::GetChildrenCore();
    }

    void ComboBoxItemDataAutomationPeer::ScrollIntoView()
    {
        // The closed ComboBox has no scrollable popup or realized list to scroll.
        if (!closed_parent()) scroll_into_view();
    }

    void ComboBoxItemDataAutomationPeer::Select()
    {
        SelectorItemAutomationPeer::Select();
        if (auto parent = ItemsControlAutomationPeer().try_as<Automation::Provider::IExpandCollapseProvider>())
            parent.Collapse();
    }

    void ComboBoxItemDataAutomationPeer::AddToSelection()
    {
        SelectorItemAutomationPeer::AddToSelection();
        if (auto parent = ItemsControlAutomationPeer().try_as<Automation::Provider::IExpandCollapseProvider>())
            parent.Collapse();
    }
#else
#include "Automation.Peers.ComboBoxItemDataAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ComboBoxItemDataAutomationPeer::ComboBoxItemDataAutomationPeer(Object const& item, Peers::ComboBoxAutomationPeer const& parent)
    {
            initialize_item(item, parent);
        }

    hstring ComboBoxItemDataAutomationPeer::GetClassNameCore() { return L"ComboBoxItem"; }

    ComboBoxItemDataAutomationPeer::Type ComboBoxItemDataAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    void ComboBoxItemDataAutomationPeer::Realize() { ScrollIntoView(); }
}
#endif
