// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SELECTORPEERS)
    AutomationPeer::Object SelectorItemAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::SelectionItem) return get_strong().as<Automation::Provider::ISelectionItemProvider>();
        if (kind == Pattern::ScrollItem) return get_strong().try_as<Automation::Provider::IScrollItemProvider>();
        return ItemAutomationPeer::GetPatternCore(kind);
    }

    bool SelectorItemAutomationPeer::IsEnabledCore()
    {
        auto parent = ItemsControlAutomationPeer();
        return parent && parent.IsEnabled() && (!owner.get() || ItemAutomationPeer::IsEnabledCore());
    }

    Selector SelectorItemAutomationPeer::selector()
    {
        auto parent = ItemsControlAutomationPeer();
        if (!parent || !parent.Owner()) throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200)); // UIA_E_ELEMENTNOTENABLED
        auto control = parent.Owner().try_as<Selector>();
        if (!control) throw hresult_illegal_method_call();
        return control;
    }

    int32_t SelectorItemAutomationPeer::item_index(Selector const& control)
    {
        if (auto container = owner.get())
        {
            auto index = control.IndexFromContainer(container);
            if (index >= 0) return index;
        }
        return get_self<SelectorImpl>(control)->index_of(Item());
    }

    int32_t SelectorItemAutomationPeer::GetPositionInSetCore()
    {
        auto parent = ItemsControlAutomationPeer();
        if (!parent) return -1;
        auto control = parent.Owner().try_as<Selector>();
        auto index = control ? item_index(control) : -1;
        return index < 0 ? -1 : index + 1;
    }

    AutomationPeer::Provider SelectorItemAutomationPeer::SelectionContainer()
    {
        return ProviderFromPeer(ItemsControlAutomationPeer());
    }

    bool SelectorItemAutomationPeer::IsSelected()
    {
        auto control = selector();
        auto index = item_index(control);
        return index < 0 ? control.SelectedItem() == Item() : get_self<SelectorImpl>(control)->selected(index);
    }

    void SelectorItemAutomationPeer::Select()
    {
        auto control = selector();
        auto index = item_index(control);
        if (index < 0) throw hresult_error(HRESULT(0x80040201));
        get_self<SelectorImpl>(control)->select_only(index);
    }

    void SelectorItemAutomationPeer::AddToSelection()
    {
        auto control = selector();
        auto index = item_index(control);
        if (index < 0) throw hresult_error(HRESULT(0x80040201));
        get_self<SelectorImpl>(control)->set_selected(index, true);
    }

    void SelectorItemAutomationPeer::RemoveFromSelection()
    {
        // ComboBox does not allow UI Automation to deselect the current item.
        auto provider = ItemsControlAutomationPeer().try_as<Automation::Provider::ISelectionProvider>();
        if (provider && provider.IsSelectionRequired() && !provider.CanSelectMultiple()) return;
        auto control = selector();
        auto index = item_index(control);
        if (index < 0) throw hresult_error(HRESULT(0x80040201));
        get_self<SelectorImpl>(control)->set_selected(index, false);
    }

    void SelectorItemAutomationPeer::scroll_into_view()
    {
        auto control = selector();
        ItemAutomationPeer::Realize();
        get_self<SelectorImpl>(control)->scroll_to(item_index(control));
    }
#else
#include "Automation.Peers.SelectorItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    SelectorItemAutomationPeer::SelectorItemAutomationPeer(Object const& item, Peers::SelectorAutomationPeer const& parent)
    {
            initialize_item(item, parent);
        }
}
#endif
