// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SelectionChangedEventArgs/SelectionChangedEventArgs.mux.h"
#include "runtime/winrt/Host.h"
#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewGroupCollapsedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewGroupExpandingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupInfo/TableViewGroupInfo.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewRow/TableViewRow.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewSortedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewSortingEventArgs.mux.h"
#endif

#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    using namespace mux::runtime;

    TableView::TableView()
    {
        auto columns = make_self<ObjectVector<Column>>();
        columns->validate = [weak = get_weak()](auto const&, auto const& next)
        {
            auto owner = weak.get();
            if (!owner) return;
            for (size_t i = 0; i < next.size(); ++i)
            {
                if (!next[i] || std::find(next.begin(), next.begin() + i, next[i]) != next.begin() + i)
                    throw hresult_invalid_argument();
                if (auto table = get_self<TableViewColumn>(next[i])->table.get(); table && table != owner->self())
                    throw hresult_illegal_method_call();
            }
        };
        columns->changed = [weak = get_weak()](auto const& old, auto const& next)
        {
            if (auto owner = weak.get())
            {
                for (auto const& value : old)
                {
                    auto column = get_self<TableViewColumn>(value);
                    column->table = {};
                    column->refresh = {};
                }
                for (auto const& value : next)
                {
                    auto column = get_self<TableViewColumn>(value);
                    column->table = owner->self().as<Tabular::TableView>();
                    column->refresh = [weak] { if (auto table = weak.get()) table->refresh(); };
                }
                if (auto sort = owner->sorted.get(); sort && std::find(next.begin(), next.end(), sort) == next.end())
                {
                    sort.SortDirection(Direction::None);
                    owner->sorted.set(nullptr);
                    owner->direction = Direction::None;
                }
                owner->refresh();
            }
        };
        initialize(ColumnsDescriptor, columns.as<winrt::Windows::Foundation::Collections::IVector<Column>>());
        rows.set(make<ObjectVector<Object>>());
        collapsed.set(make<ObjectVector<Object>>());
    }

    TableView::~TableView()
    {
        try { if (sourceToken) source.get().CollectionChanged(sourceToken); }
        catch (...) { /* The collection may already have disconnected. */ }
    }

    void TableView::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ItemsSourceDescriptor)
        {
            auto view = next.try_as<Controls::ItemsSourceView>();
            if (next && !view) view = Controls::ItemsSourceView(next);
            if (sourceToken) source.get().CollectionChanged(std::exchange(sourceToken, event_token{}));
            source.set(view);
            collapsed.get().Clear();
            if (view)
                sourceToken = view.CollectionChanged([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto table = weak.get()) table->refresh();
                });
        }
        if (&key == &SelectedItemDescriptor || &key == &SelectedIndexDescriptor) return;
        if (&key == &SelectionModeDescriptor && SelectionMode() == TableViewSelectionMode::None) DeselectAll();
        if (key.owner == L"Microsoft.UI.Xaml.Controls.Tabular.TableView") refresh();
    }

    void TableView::select(int32_t index, Object const& item)
    {
        auto before = SelectedItem();
        auto previous = SelectedIndex();
        if (previous == index && before == item) return;
        update(SelectedIndexDescriptor, Source::Inherited, box_value(index));
        update(SelectedItemDescriptor, Source::Inherited, item);
        if (auto host = repeater.get())
            for (auto i : { previous, index })
                if (i >= 0)
                    if (auto row = host.TryGetElement(i).try_as<Tabular::TableViewRow>())
                        get_self<TableViewRow>(row)->selected(i == index);
        if (before != item)
            emit(L"Microsoft.UI.Xaml.Controls.Tabular.TableView.SelectionChanged",
                Controls::implementation::SelectionChangedEventArgs::create(self(), before, item));
    }

    void TableView::Select(int32_t index)
    {
        if (index < 0) { DeselectAll(); return; }
        if (SelectionMode() == TableViewSelectionMode::None || uint32_t(index) >= displayed().Size()) return;
        auto item = displayed().GetAt(index);
        if (!item.try_as<Tabular::TableViewGroupInfo>()) select(index, item);
    }

    void TableView::DeselectAll() { select(-1, nullptr); }

    int32_t TableView::IndexOf(Object const& item)
    {
        auto values = displayed();
        for (uint32_t i = 0; i < values.Size(); ++i)
            if (same_item(values.GetAt(i), item)) return int32_t(i);
        return -1;
    }

    void TableView::expand(Object const& key, bool expanded)
    {
        auto view = ItemsSource().try_as<Data::ICollectionView>();
        if (!view || !view.CollectionGroups()) return;
        auto hidden = collapsed.get();
        for (auto const& entry : view.CollectionGroups())
        {
            auto group = entry.as<Data::ICollectionViewGroup>();
            auto name = group.Group();
            if (key && !same_item(key, name)) continue;
            uint32_t index{};
            if (hidden.IndexOf(entry, index) != expanded) continue;
            if (expanded)
            {
                emit(L"Microsoft.UI.Xaml.Controls.Tabular.TableView.GroupExpanding",
                    make<TableViewGroupExpandingEventArgs>(name, entry));
                hidden.RemoveAt(index);
            }
            else hidden.Append(entry);
            for (auto const& row : displayed())
                if (auto info = row.try_as<Tabular::TableViewGroupInfo>(); info && info.Group() == entry)
                    get_self<TableViewGroupInfo>(info)->update(expanded);
            if (!expanded)
                emit(L"Microsoft.UI.Xaml.Controls.Tabular.TableView.GroupCollapsed",
                    make<TableViewGroupCollapsedEventArgs>(name, entry));
        }
        refresh();
    }

    void TableView::order(std::vector<Object>& values)
    {
        auto column = sorted.get();
        if (!column || direction == Direction::None) return;
        auto comparer = column.CustomSortComparer();
        auto path = column.as<Tabular::ITableViewColumnOverrides>().GetSortMemberPathCore();
        auto ascending = direction == Direction::Ascending;
        std::stable_sort(values.begin(), values.end(), [&](auto const& a, auto const& b)
        {
            auto left = ascending ? a : b;
            auto right = ascending ? b : a;
            if (comparer) return comparer.Compare(left, right) < 0;
            auto x = item_value(left, path), y = item_value(right, path);
            if (!x || !y) return !x && !!y;
            using winrt::Windows::Foundation::IPropertyValue;
            auto first = x.try_as<IPropertyValue>(), second = y.try_as<IPropertyValue>();
            // Compare each value by category first to keep the ordering transitive
            // even when a binding returns mixed numbers, strings and NaNs.
            bool numeric = first && first.IsNumericScalar();
            if (numeric != bool(second && second.IsNumericScalar())) return numeric;
            if (numeric)
            {
                auto l = first.GetDouble(), r = second.GetDouble();
                if (std::isnan(l) || std::isnan(r)) return std::isnan(l) && !std::isnan(r);
                return l < r;
            }
            return item_text(x) < item_text(y);
        });
    }

    void TableView::refresh()
    {
        if (refreshing) { pending = true; return; }
        refreshing = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ refreshing };
        do
        {
            pending = false;
            auto before = SelectedItem();
            std::vector<Object> values;
            auto view = ItemsSource().try_as<Data::ICollectionView>();
            if (view && view.CollectionGroups())
            {
                for (auto const& entry : view.CollectionGroups())
                {
                    auto group = entry.as<Data::ICollectionViewGroup>();
                    auto items = item_snapshot(group.GroupItems());
                    uint32_t index{};
                    bool expanded = !collapsed.get().IndexOf(entry, index);
                    values.push_back(make<TableViewGroupInfo>(group.Group(), entry, int32_t(items.size()), expanded));
                    if (expanded)
                    {
                        order(items);
                        values.insert(values.end(), items.begin(), items.end());
                    }
                }
            }
            else if (auto data = source.get())
            {
                for (int32_t i = 0; i < data.Count(); ++i) values.push_back(data.GetAt(i));
                order(values);
            }
            auto next = make<ObjectVector<Object>>();
            next.ReplaceAll(values);
            rows.set(next);
            auto index = before ? IndexOf(before) : -1;
            select(index, index < 0 ? nullptr : next.GetAt(index));
            rebuild();
        } while (pending);
    }

    bool TableView::SortByColumn(Column const& column, Direction value)
    {
        uint32_t index{};
        if (sorting || !column || !Columns().IndexOf(column, index)) return false;
        if (value == Direction::None && sorted.get() != column) return false;
        if (value != Direction::None && !column.CustomSortComparer() &&
            column.as<Tabular::ITableViewColumnOverrides>().GetSortMemberPathCore().empty()) return false;
        sorting = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ sorting };
        auto args = make<TableViewSortingEventArgs>(column, value);
        emit(L"Microsoft.UI.Xaml.Controls.Tabular.TableView.Sorting", args);
        if (args.Cancel() || !Columns().IndexOf(column, index)) return false;
        auto previous = sorted.get();
        auto old = direction;
        sorted.set(value == Direction::None ? nullptr : column);
        direction = value;
        try
        {
            if (previous && previous != column) previous.SortDirection(Direction::None);
            column.SortDirection(value);
            refresh();
        }
        catch (...)
        {
            sorted.set(previous);
            direction = old;
            column.SortDirection(Direction::None);
            if (previous) previous.SortDirection(old);
            throw;
        }
        emit(L"Microsoft.UI.Xaml.Controls.Tabular.TableView.Sorted", make<TableViewSortedEventArgs>(column, value));
        return true;
    }

    bool TableView::ToggleSortDirection(Column const& column)
    {
        if (!column) return false;
        auto cycle = column.SortCycle();
        bool reverse = cycle == TableViewSortCycle::DescendingAscending || cycle == TableViewSortCycle::DescendingAscendingNone;
        bool clear = cycle == TableViewSortCycle::AscendingDescendingNone || cycle == TableViewSortCycle::DescendingAscendingNone;
        auto first = reverse ? Direction::Descending : Direction::Ascending;
        auto second = reverse ? Direction::Ascending : Direction::Descending;
        auto value = column.SortDirection();
        return SortByColumn(column, value == first ? second : value == second && clear ? Direction::None : first);
    }

    bool TableView::ClearSort() { return SortByColumn(sorted.get(), Direction::None); }
}
#endif
