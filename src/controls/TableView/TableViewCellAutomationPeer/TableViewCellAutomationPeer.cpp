// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEPEERS)
    int32_t TableViewCellAutomationPeer::Row()
    {
        return get_self<TableViewRow>(row_of(Owner()))->index;
    }

    int32_t TableViewCellAutomationPeer::Column()
    {
        uint32_t index{};
        if (!cells_of(row_of(Owner())).IndexOf(Owner(), index)) throw hresult_error(RO_E_CLOSED);
        return int32_t(index);
    }

    Raw TableViewCellAutomationPeer::ContainingGrid()
    {
        return ProviderFromPeer(FEPeer::CreatePeerForElement(table_of(Owner())));
    }

    com_array<Raw> TableViewCellAutomationPeer::GetColumnHeaderItems()
    {
        auto headers = FEPeer::CreatePeerForElement(table_of(Owner())).as<Automation::Provider::ITableProvider>().GetColumnHeaders();
        auto index = uint32_t(Column());
        if (index >= headers.size()) return {};
        return { headers[index] };
    }

    hstring TableViewCellAutomationPeer::GetLocalizedControlTypeCore()
    {
        auto type = mux::runtime::tabular_string(L"TableViewCellLocalizedControlType", {});
        return type.empty() ? FrameworkElementAutomationPeer::GetLocalizedControlTypeCore() : type;
    }

    hstring TableViewCellAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (!name.empty()) return name;
        auto cell = Owner().try_as<Controls::Border>();
        if (!cell) return {};
        auto content = cell.Child();
        if (auto label = content.try_as<Controls::TextBlock>()) name = label.Text();
        else if (auto check = content.try_as<Controls::CheckBox>())
        {
            if (auto state = check.IsChecked())
                name = state.Value() ? mux::runtime::tabular_string(L"TableViewBooleanTrue", L"True") :
                    mux::runtime::tabular_string(L"TableViewBooleanFalse", L"False");
        }
        else if (content)
        {
            if (auto peer = FEPeer::CreatePeerForElement(content)) name = peer.GetName();
            if (name.empty()) return {};
        }
        if (name.empty()) name = mux::runtime::tabular_string(L"TableViewCellBlankName", L"blank");

        // A reachable column header already supplies the context through ITableItemProvider.
        auto table = table_of(cell);
        auto implementation = get_self<TableView>(table);
        auto strip = implementation->headers.get();
        if (strip && strip.Visibility() == Xaml::Visibility::Visible) return name;
        auto columns = implementation->visible_columns();
        auto index = uint32_t(Column());
        if (index >= columns.size()) return name;
        return mux::runtime::tabular_pair(L"TableViewCellNameFormat", L"%1!s!, %2!s!",
            mux::runtime::item_text(columns[index].Header()), name);
    }
#else
#include "Controls.Tabular.TableViewCellAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewCellAutomationPeer::TableViewCellAutomationPeer(Xaml::FrameworkElement const& value) { owner = value; }

    Type TableViewCellAutomationPeer::GetAutomationControlTypeCore() { return Type::DataItem; }

    Object TableViewCellAutomationPeer::GetPatternCore(Pattern const& kind)
    {
            if (kind == Pattern::GridItem) return get_strong().as<Automation::Provider::IGridItemProvider>();
            if (kind == Pattern::TableItem) return get_strong().as<Automation::Provider::ITableItemProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }

    int32_t TableViewCellAutomationPeer::ColumnSpan() { return 1; }

    int32_t TableViewCellAutomationPeer::RowSpan() { return 1; }

    com_array<Provider> TableViewCellAutomationPeer::GetRowHeaderItems() { return {}; }
}
#endif
