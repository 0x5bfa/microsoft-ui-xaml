// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ComboBox/ComboBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ComboBoxItem/ComboBoxItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ComboBoxAutomationPeer/ComboBoxAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ComboBoxItemAutomationPeer/ComboBoxItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ComboBoxItemDataAutomationPeer/ComboBoxItemDataAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using ComboImpl = Controls::implementation::ComboBox;
    using RowImpl = Controls::implementation::ComboBoxItem;

    Peers::ItemAutomationPeer ComboBoxAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
        return Peers::ComboBoxItemDataAutomationPeer(item, get_strong().as<Peers::ComboBoxAutomationPeer>());
    }

    AutomationPeer::Object ComboBoxAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        auto control = Owner().try_as<Controls::ComboBox>();
        if (!control) return nullptr;
        if (kind == Pattern::ExpandCollapse) return get_strong().as<Automation::Provider::IExpandCollapseProvider>();
        if (kind == Pattern::Window && control.IsDropDownOpen())
            return get_strong().as<Automation::Provider::IWindowProvider>();
        if (kind == Pattern::Value && control.IsEditable()) return get_strong().as<Automation::Provider::IValueProvider>();
        return SelectorAutomationPeer::GetPatternCore(kind);
    }

    collections::IVector<AutomationPeer::Peer> ComboBoxAutomationPeer::GetChildrenCore()
    {
        auto control = Owner().try_as<Controls::ComboBox>();
        if (!control) return single_threaded_vector<Peer>();
        auto combo = get_self<ComboImpl>(control);
        auto result = control.IsDropDownOpen() ? ItemsControlAutomationPeer::GetChildrenCore() : single_threaded_vector<Peer>();
        if (control.IsDropDownOpen())
            if (auto layer = combo->light_dismiss())
                if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(layer)) result.Append(peer);
        if (control.IsEditable())
            if (auto text = combo->editable_text())
                if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(text)) result.InsertAt(0, peer);
        return result;
    }

    hstring ComboBoxAutomationPeer::GetNameCore()
    {
        auto result = SelectorAutomationPeer::GetNameCore();
        if (auto control = Owner().try_as<Controls::ComboBox>(); result.empty() && control)
            result = mux::runtime::item_text(control.Header());
        return result;
    }

    hstring ComboBoxAutomationPeer::GetHelpTextCore()
    {
        auto result = SelectorAutomationPeer::GetHelpTextCore();
        if (auto control = Owner().try_as<Controls::ComboBox>(); result.empty() && control && control.SelectedIndex() < 0)
            result = control.PlaceholderText();
        return result;
    }

    bool ComboBoxAutomationPeer::IsReadOnly()
    {
        return !IsEnabled() || !Owner().as<Controls::ComboBox>().IsEditable();
    }

    hstring ComboBoxAutomationPeer::Value()
    {
        auto value = Owner().as<Controls::ComboBox>().SelectionBoxItem();
        if (auto text = value.try_as<Controls::TextBlock>()) return text.Text();
        return mux::runtime::item_text(value);
    }

    void ComboBoxAutomationPeer::SetValue(hstring const&)
    {
        // Editing belongs to the TextBox peer. ComboBox rejects IValueProvider::SetValue.
        throw hresult_error(HRESULT(0x80131509)); // UIA_E_INVALIDOPERATION
    }

    Automation::ExpandCollapseState ComboBoxAutomationPeer::ExpandCollapseState()
    {
        return Owner().as<Controls::ComboBox>().IsDropDownOpen() ?
            Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

    void ComboBoxAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::ComboBox>().IsDropDownOpen(true);
    }

    void ComboBoxAutomationPeer::Collapse()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::ComboBox>().IsDropDownOpen(false);
    }

    void ComboBoxAutomationPeer::Close()
    {
        if (Owner().as<Controls::ComboBox>().IsDropDownOpen()) Collapse();
    }

    void ComboBoxAutomationPeer::SetVisualState(Automation::WindowVisualState const& state)
    {
        if (state != VisualState()) throw hresult_error(HRESULT(0x80131509));
    }

    bool ComboBoxAutomationPeer::WaitForInputIdle(int32_t milliseconds)
    {
        if (milliseconds < 0) throw hresult_invalid_argument();
        auto control = Owner();
        return control && control.DispatcherQueue() && control.DispatcherQueue().HasThreadAccess();
    }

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
}
