// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEPEERS)
    void TableViewColumnHeaderAutomationPeer::Invoke()
    {
        auto table = table_of(Owner());
        auto column = Owner().as<Tabular::TableViewColumnHeader>().Column();
        if (!column || !table.CanUserSortColumns() || !column.CanUserSort()) throw hresult_illegal_method_call();
        table.ToggleSortDirection(column);
    }

    hstring TableViewColumnHeaderAutomationPeer::GetHelpTextCore()
    {
        using mux::runtime::tabular_string;
        auto help = FrameworkElementAutomationPeer::GetHelpTextCore();
        if (!help.empty()) return help;
        auto header = Owner().as<Tabular::TableViewColumnHeader>();
        auto column = header.Column();
        if (!column) return {};
        auto table = table_of(header);
        auto append = [&](hstring const& value)
        {
            help = mux::runtime::tabular_pair(L"TableViewColumnHeaderHelpTextFormat", L"%1!s!. %2!s!", help, value);
        };
        if (auto tip = column.HeaderToolTip().try_as<hstring>(); tip && *tip != GetNameCore()) help = *tip;
        switch (column.SortDirection())
        {
        case Tabular::SortDirection::Ascending:
            append(tabular_string(L"TableViewSortAscendingHelpText", L"Sorted ascending"));
            break;
        case Tabular::SortDirection::Descending:
            append(tabular_string(L"TableViewSortDescendingHelpText", L"Sorted descending"));
            break;
        default:
            if (table.CanUserSortColumns() && column.CanUserSort())
                append(tabular_string(L"TableViewSortNoneHelpText", L"Not sorted"));
            break;
        }
        if (table.CanUserReorderColumns() && get_self<TableView>(table)->visible_columns().size() > 1)
            append(tabular_string(L"TableViewColumnMoveHelpText", L"Ctrl+Shift+Left or Right to move the column"));
        return help;
    }

    hstring TableViewColumnHeaderAutomationPeer::GetNameCore()
    {
        auto column = Owner().as<Tabular::TableViewColumnHeader>().Column();
        return column ? mux::runtime::item_text(column.Header()) : FrameworkElementAutomationPeer::GetNameCore();
    }
#else
#include "Controls.Tabular.TableViewColumnHeaderAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    TableViewColumnHeaderAutomationPeer::TableViewColumnHeaderAutomationPeer(Tabular::TableViewColumnHeader const& value) { owner = value; }

    Type TableViewColumnHeaderAutomationPeer::GetAutomationControlTypeCore() { return Type::HeaderItem; }

    Object TableViewColumnHeaderAutomationPeer::GetPatternCore(Pattern const& kind)
    {
            if (kind == Pattern::Invoke) return get_strong().as<Automation::Provider::IInvokeProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
}
#endif
