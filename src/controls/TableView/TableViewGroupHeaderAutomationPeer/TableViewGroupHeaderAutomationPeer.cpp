// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEPEERS)
    int32_t TableViewGroupHeaderAutomationPeer::Row()
    {
        return host_of(table_of(Owner())).GetElementIndex(Owner());
    }

    int32_t TableViewGroupHeaderAutomationPeer::ColumnSpan()
    {
        return std::max(1, int32_t(get_self<TableView>(table_of(Owner()))->visible_columns().size()));
    }

    Raw TableViewGroupHeaderAutomationPeer::ContainingGrid()
    {
        return ProviderFromPeer(FEPeer::CreatePeerForElement(table_of(Owner())));
    }

    Automation::ExpandCollapseState TableViewGroupHeaderAutomationPeer::ExpandCollapseState()
    {
        using State = Automation::ExpandCollapseState;
        auto group = Owner().as<Tabular::TableViewGroupHeader>();
        if (!group.IsExpandable()) return State::LeafNode;
        return group.IsExpanded() ? State::Expanded : State::Collapsed;
    }

    void TableViewGroupHeaderAutomationPeer::change(bool expanded)
    {
        auto group = Owner().as<Tabular::TableViewGroupHeader>();
        if (!group.IsExpandable()) throw hresult_illegal_method_call();
        auto info = group.DataContext().as<Tabular::TableViewGroupInfo>();
        if (expanded) table_of(group).ExpandGroup(info.Key());
        else table_of(group).CollapseGroup(info.Key());
    }

    hstring TableViewGroupHeaderAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (!name.empty()) return name;
        auto info = Owner().as<Tabular::TableViewGroupHeader>().DataContext().try_as<Tabular::TableViewGroupInfo>();
        return info ? mux::runtime::tabular_pair(L"TableViewGroupHeaderNameFormat", L"%1!s! %2!s!",
            info.KeyText(), info.ItemCountText()) : hstring{};
    }
#else
#include "Controls.Tabular.TableViewGroupHeaderAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewGroupHeaderAutomationPeer::TableViewGroupHeaderAutomationPeer(Tabular::TableViewGroupHeader const& value) { owner = value; }

    Type TableViewGroupHeaderAutomationPeer::GetAutomationControlTypeCore() { return Type::Group; }

    Object TableViewGroupHeaderAutomationPeer::GetPatternCore(Pattern const& kind)
    {
            if (kind == Pattern::GridItem) return get_strong().as<Automation::Provider::IGridItemProvider>();
            if (kind == Pattern::ExpandCollapse) return get_strong().as<Automation::Provider::IExpandCollapseProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }

    int32_t TableViewGroupHeaderAutomationPeer::Column() { return 0; }

    int32_t TableViewGroupHeaderAutomationPeer::RowSpan() { return 1; }

    void TableViewGroupHeaderAutomationPeer::Expand() { change(true); }

    void TableViewGroupHeaderAutomationPeer::Collapse() { change(false); }
}
#endif
