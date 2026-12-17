// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PIVOTPEERS)
    AutomationPeer::Object PivotItemDataAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::SelectionItem) return get_strong().as<Automation::Provider::ISelectionItemProvider>();
        if (kind == Pattern::ScrollItem) return get_strong().as<Automation::Provider::IScrollItemProvider>();
        return ItemAutomationPeer::GetPatternCore(kind);
    }

    hstring PivotItemDataAutomationPeer::GetNameCore()
    {
        if (auto page = Item().try_as<Controls::PivotItem>()) return mux::runtime::item_text(page.Header());
        return ItemAutomationPeer::GetNameCore();
    }

    AutomationPeer::Provider PivotItemDataAutomationPeer::SelectionContainer() { return ProviderFromPeer(ItemsControlAutomationPeer()); }

    bool PivotItemDataAutomationPeer::IsSelected()
    {
        auto parent = ItemsControlAutomationPeer();
        return parent && parent.Owner().as<Controls::Pivot>().SelectedItem() == Item();
    }

    void PivotItemDataAutomationPeer::Select()
    {
        auto parent = ItemsControlAutomationPeer();
        if (!parent || !parent.Owner() || GetPositionInSetCore() < 1) throw hresult_error(HRESULT(0x80040201));
        auto pivot = parent.Owner().as<Controls::Pivot>();
        if (pivot.IsLocked() && !IsSelected()) throw hresult_illegal_method_call();
        pivot.SelectedItem(Item());
    }

    void PivotItemDataAutomationPeer::AddToSelection()
    {
        if (!IsSelected()) throw hresult_illegal_method_call();
    }

    void PivotItemDataAutomationPeer::RemoveFromSelection()
    {
        if (IsSelected()) throw hresult_illegal_method_call();
    }
#else
#include "Automation.Peers.PivotItemDataAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    PivotItemDataAutomationPeer::PivotItemDataAutomationPeer(Object const& item, Peers::PivotAutomationPeer const& parent)
    {
            initialize_item(item, parent);
        }

    PivotItemDataAutomationPeer::Type PivotItemDataAutomationPeer::GetAutomationControlTypeCore() { return Type::TabItem; }

    void PivotItemDataAutomationPeer::Realize() { Select(); ItemAutomationPeer::Realize(); }

    void PivotItemDataAutomationPeer::ScrollIntoView() { Select(); }
}
#endif
