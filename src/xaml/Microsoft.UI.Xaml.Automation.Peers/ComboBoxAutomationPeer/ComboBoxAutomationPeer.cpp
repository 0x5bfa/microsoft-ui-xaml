// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COMBOBOXPEERS)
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
#else
#include "Automation.Peers.ComboBoxAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ComboBoxAutomationPeer::ComboBoxAutomationPeer(Controls::ComboBox const& value) { owner = value; }

    hstring ComboBoxAutomationPeer::GetClassNameCore() { return L"ComboBox"; }

    ComboBoxAutomationPeer::Type ComboBoxAutomationPeer::GetAutomationControlTypeCore() { return Type::ComboBox; }

    bool ComboBoxAutomationPeer::IsSelectionRequired() { return true; }

    bool ComboBoxAutomationPeer::IsModal() { return true; }

    bool ComboBoxAutomationPeer::IsTopmost() { return true; }

    bool ComboBoxAutomationPeer::Maximizable() { return false; }

    bool ComboBoxAutomationPeer::Minimizable() { return false; }

    Automation::WindowInteractionState ComboBoxAutomationPeer::InteractionState() { return Automation::WindowInteractionState::Running; }

    Automation::WindowVisualState ComboBoxAutomationPeer::VisualState() { return Automation::WindowVisualState::Normal; }
}
#endif
