// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEPEERS)
    int32_t TableViewAutomationPeer::ColumnCount()
    {
        return int32_t(get_self<TableView>(table_of(Owner()))->visible_columns().size());
    }

    int32_t TableViewAutomationPeer::RowCount()
    {
        return int32_t(get_self<TableView>(table_of(Owner()))->displayed().Size());
    }

    Raw TableViewAutomationPeer::GetItem(int32_t row, int32_t column)
    {
        if (row < 0 || column < 0 || row >= RowCount() || column >= ColumnCount()) throw hresult_out_of_bounds();
        auto item = host_of(table_of(Owner())).GetOrCreateElement(row);
        if (auto container = item.try_as<Tabular::TableViewRow>())
            item = cells_of(container).GetAt(column);
        return ProviderFromPeer(FEPeer::CreatePeerForElement(item));
    }

    com_array<Raw> TableViewAutomationPeer::GetColumnHeaders()
    {
        auto table = table_of(Owner());
        table.ApplyTemplate();
        auto strip = get_self<TableView>(table)->headers.get();
        if (!strip || strip.Visibility() != Xaml::Visibility::Visible) return {};
        std::vector<Raw> result;
        for (auto const& child : strip.Children())
            result.push_back(ProviderFromPeer(FEPeer::CreatePeerForElement(child)));
        return com_array<Raw>(result);
    }

    com_array<Raw> TableViewAutomationPeer::GetSelection()
    {
        auto table = table_of(Owner());
        auto index = table.SelectedIndex();
        if (index < 0 || index >= RowCount()) return {};
        return { ProviderFromPeer(FEPeer::CreatePeerForElement(host_of(table).GetOrCreateElement(index))) };
    }

    Peers TableViewAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        auto host = host_of(table_of(Owner()));
        for (auto const& header : GetColumnHeaders()) result.Append(PeerFromProvider(header));
        for (auto const& child : Element::node(host).children())
            if (auto peer = FEPeer::CreatePeerForElement(child)) result.Append(peer);
        return result;
    }

    Raw TableViewAutomationPeer::FindItemByProperty(Provider const& start, Automation::AutomationProperty const& key,
        Object const& value)
    {
        using Id = Automation::AutomationElementIdentifiers;
        auto table = table_of(Owner());
        auto host = host_of(table);
        int32_t first{};
        if (start)
        {
            auto peer = PeerFromProvider(start).try_as<FEPeer>();
            if (!peer || (first = host.GetElementIndex(peer.Owner())) < 0) throw hresult_invalid_argument();
            ++first;
        }
        if (key && key != Id::NameProperty() && key != Id::ClassNameProperty() && key != Id::AutomationIdProperty())
            throw hresult_invalid_argument();
        for (auto i = first, count = RowCount(); i < count; ++i)
        {
            auto peer = FEPeer::CreatePeerForElement(host.GetOrCreateElement(i));
            if (!key || mux::runtime::same_item(value, box_value(key == Id::NameProperty() ? peer.GetName() :
                key == Id::ClassNameProperty() ? peer.GetClassName() : peer.GetAutomationId()))) return ProviderFromPeer(peer);
        }
        return nullptr;
    }
#else
#include "Controls.Tabular.TableViewAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewAutomationPeer::TableViewAutomationPeer(Tabular::TableView const& value) { owner = value; }

    Type TableViewAutomationPeer::GetAutomationControlTypeCore() { return Type::DataGrid; }

    Object TableViewAutomationPeer::GetPatternCore(Pattern const& kind)
    {
            if (kind == Pattern::Grid) return get_strong().as<Automation::Provider::IGridProvider>();
            if (kind == Pattern::Table) return get_strong().as<Automation::Provider::ITableProvider>();
            if (kind == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            if (kind == Pattern::ItemContainer) return get_strong().as<Automation::Provider::IItemContainerProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }

    bool TableViewAutomationPeer::CanSelectMultiple() { return false; }

    bool TableViewAutomationPeer::IsSelectionRequired() { return false; }

    com_array<Provider> TableViewAutomationPeer::GetRowHeaders() { return {}; }

    Automation::RowOrColumnMajor TableViewAutomationPeer::RowOrColumnMajor() { return Automation::RowOrColumnMajor::RowMajor; }
}
#endif
