// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COMBOBOXPEERS)
    Controls::ComboBox ComboBoxItemAutomationPeer::closed_parent()
    {
        auto row = Owner().try_as<Controls::ComboBoxItem>();
        auto parent = row ? get_self<RowImpl>(row)->parent_combo() : nullptr;
        return parent && !parent.IsDropDownOpen() ? parent : nullptr;
    }

    bool ComboBoxItemAutomationPeer::IsOffscreenCore()
    {
        if (closed_parent()) return !Owner().as<Controls::ComboBoxItem>().IsSelected();
        return FrameworkElementAutomationPeer::IsOffscreenCore();
    }

    AutomationPeer::Rect ComboBoxItemAutomationPeer::GetBoundingRectangleCore()
    {
        if (auto parent = closed_parent())
        {
            if (!Owner().as<Controls::ComboBoxItem>().IsSelected()) return {};
            if (auto label = get_self<ComboImpl>(parent)->presenter())
                return Xaml::implementation::UIElement::node(label).absolute();
            return {};
        }
        return FrameworkElementAutomationPeer::GetBoundingRectangleCore();
    }

    collections::IVector<AutomationPeer::Peer> ComboBoxItemAutomationPeer::GetChildrenCore()
    {
        if (auto parent = closed_parent(); parent && Owner().as<Controls::ComboBoxItem>().IsSelected())
            if (auto label = get_self<ComboImpl>(parent)->presenter())
                return Peers::FrameworkElementAutomationPeer(label).GetChildren();
        return FrameworkElementAutomationPeer::GetChildrenCore();
    }
#else
#include "Automation.Peers.ComboBoxItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ComboBoxItemAutomationPeer::ComboBoxItemAutomationPeer(Controls::ComboBoxItem const& value) { owner = value; }

    hstring ComboBoxItemAutomationPeer::GetClassNameCore() { return L"ComboBoxItem"; }

    ComboBoxItemAutomationPeer::Type ComboBoxItemAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }
}
#endif
