// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/winrt/Host.h"
#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewAutomationPeer/TableViewAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewCellAutomationPeer/TableViewCellAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeader/TableViewColumnHeader.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeaderAutomationPeer/TableViewColumnHeaderAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupHeader/TableViewGroupHeader.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupHeaderAutomationPeer/TableViewGroupHeaderAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewRow/TableViewRow.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewRowAutomationPeer/TableViewRowAutomationPeer.mux.h"
#endif

#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml/Resources/TabularStrings.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    using FEPeer = Automation::Peers::FrameworkElementAutomationPeer;
    using Raw = Automation::Provider::IRawElementProviderSimple;
    using Peers = winrt::Windows::Foundation::Collections::IVector<Automation::Peers::AutomationPeer>;
    using Element = Xaml::implementation::UIElement;

    TableView::Peer TableView::OnCreateAutomationPeer()
    {
        return Tabular::TableViewAutomationPeer(self().as<Tabular::TableView>());
    }

    TableViewColumnHeader::Peer TableViewColumnHeader::OnCreateAutomationPeer()
    {
        return Tabular::TableViewColumnHeaderAutomationPeer(self().as<Tabular::TableViewColumnHeader>());
    }

    TableViewGroupHeader::Peer TableViewGroupHeader::OnCreateAutomationPeer()
    {
        return Tabular::TableViewGroupHeaderAutomationPeer(self().as<Tabular::TableViewGroupHeader>());
    }

    TableViewRow::Peer TableViewRow::OnCreateAutomationPeer()
    {
        return Tabular::TableViewRowAutomationPeer(self().as<Tabular::TableViewRow>());
    }

    template<typename T>
    static T ancestor(Xaml::UIElement element)
    {
        for (; element; element = Element::node(element).visual_parent())
            if (auto match = element.try_as<T>()) return match;
        throw hresult_error(RO_E_CLOSED);
    }

    static Tabular::TableView table_of(Xaml::UIElement const& element)
    {
        return ancestor<Tabular::TableView>(element);
    }

    static Tabular::TableViewRow row_of(Xaml::UIElement const& element)
    {
        return ancestor<Tabular::TableViewRow>(element);
    }

    static auto cells_of(Tabular::TableViewRow const& row)
    {
        auto panel = get_self<TableViewRow>(row)->cells.get();
        if (!panel) throw hresult_error(RO_E_CLOSED);
        return panel.Children();
    }

    static auto host_of(Tabular::TableView const& table)
    {
        table.ApplyTemplate();
        auto host = get_self<TableView>(table)->repeater.get();
        if (!host) throw hresult_error(RO_E_CLOSED);
        return host;
    }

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

    Raw TableViewRowAutomationPeer::SelectionContainer()
    {
        return ProviderFromPeer(FEPeer::CreatePeerForElement(table_of(Owner())));
    }

    bool TableViewRowAutomationPeer::IsSelected()
    {
        return row_of(Owner()).IsSelected();
    }

    void TableViewRowAutomationPeer::Select()
    {
        auto item = row_of(Owner());
        table_of(item).Select(get_self<TableViewRow>(item)->index);
    }

    void TableViewRowAutomationPeer::AddToSelection()
    {
        if (!IsSelected() && table_of(Owner()).SelectedIndex() >= 0) throw hresult_illegal_method_call();
        Select();
    }

    void TableViewRowAutomationPeer::RemoveFromSelection()
    {
        auto item = row_of(Owner());
        table_of(item).Deselect(get_self<TableViewRow>(item)->index);
    }

    Peers TableViewRowAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        for (auto const& cell : cells_of(row_of(Owner()))) result.Append(FEPeer::CreatePeerForElement(cell));
        return result;
    }

    hstring TableViewRowAutomationPeer::GetNameCore()
    {
        auto separator = mux::runtime::tabular_string(L"TableViewCellTextSeparator", L", ");
        std::wstring label;
        for (auto const& child : GetChildrenCore())
        {
            auto name = child.GetName();
            if (name.empty()) continue;
            if (!label.empty()) label += separator.c_str();
            label += name;
        }
        return label.empty() ? FrameworkElementAutomationPeer::GetNameCore() : hstring(label);
    }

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
}
#endif
