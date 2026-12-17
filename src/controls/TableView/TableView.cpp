// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEDATA)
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
#elif defined(WINUI_XAML_TABLEPEERS)
    TableView::Peer TableView::OnCreateAutomationPeer()
    {
        return Tabular::TableViewAutomationPeer(self().as<Tabular::TableView>());
    }
#elif defined(WINUI_XAML_TABLEREORDER)
    bool TableView::begin_reorder(Column const& column)
    {
        auto strip = headers.get();
        if (!CanUserReorderColumns() || !column || dragged.get() || !strip ||
            strip.Visibility() != Xaml::Visibility::Visible) return false;
        auto columns = Columns();
        uint32_t from{};
        if (!columns.IndexOf(column, from) || column.Visibility() != Xaml::Visibility::Visible) return false;
        std::vector<Column> order(columns.Size(), nullptr);
        columns.GetMany(0, order);
        size_t frozen = prefix(order);
        for (uint32_t i = 0; i < order.size(); ++i)
        {
            if (i == from || order[i].Visibility() != Xaml::Visibility::Visible || (i < frozen) != (from < frozen)) continue;
            auto candidate = order;
            candidate.erase(candidate.begin() + from);
            candidate.insert(candidate.begin() + i, column);
            if (prefix(candidate) != frozen) continue;
            dragged = column;
            return true;
        }
        return false;
    }

    bool TableView::reorder(double translation, bool commit)
    {
        auto column = dragged.get();
        if (!column || !std::isfinite(translation)) return false;
        auto columns = Columns();
        uint32_t from{};
        if (!CanUserReorderColumns() || !columns.IndexOf(column, from))
        {
            cancel_reorder();
            return false;
        }
        auto delta = FlowDirection() == Xaml::FlowDirection::RightToLeft ? -translation : translation;
        std::vector<Column> order(columns.Size(), nullptr);
        columns.GetMany(0, order);
        auto frozen = prefix(order);
        uint32_t target = from;
        double distance{};
        int step = delta < 0 ? -1 : 1;
        for (int i = int(from) + step; i >= 0 && i < int(order.size()); i += step)
        {
            if ((size_t(i) < frozen) != (from < frozen)) break;
            if (order[i].Visibility() != Xaml::Visibility::Visible) continue;
            distance += order[i].ActualWidth();
            if (std::abs(delta) < distance - order[i].ActualWidth() / 2) break;
            auto candidate = order;
            candidate.erase(candidate.begin() + from);
            candidate.insert(candidate.begin() + i, column);
            if (prefix(candidate) != frozen) break;
            target = uint32_t(i);
        }
        if (!commit)
        {
            preview_reorder(column, columns.GetAt(target));
            return true;
        }
        cancel_reorder();
        if (target == from) return true;
        order.erase(order.begin() + from);
        order.insert(order.begin() + target, column);
        columns.ReplaceAll(order);
        emit(L"Microsoft.UI.Xaml.Controls.Tabular.TableView.ColumnReordered",
            make<TableViewColumnReorderedEventArgs>(column, int32_t(from), int32_t(target)));
        return true;
    }

    void TableView::preview_reorder(Column const& source, Column const& target)
    {
        if (auto strip = headers.get())
            for (auto const& child : strip.Children())
            {
                auto header = child.as<Tabular::TableViewColumnHeader>();
                auto field = header.Column();
                header.Opacity(field == source ? 0.55 : field == target ? 0.8 : 1.0);
            }
    }

    void TableView::cancel_reorder()
    {
        if (!dragged.get()) return;
        dragged = {};
        preview_reorder(nullptr, nullptr);
    }
#elif defined(WINUI_XAML_TABLEVISUALS)
    std::vector<TableView::Column> TableView::visible_columns()
    {
        std::vector<Column> result;
        for (auto const& column : Columns())
            if (column.Visibility() == Xaml::Visibility::Visible) result.push_back(column);
        return result;
    }

    void TableView::update_columns()
    {
        auto fields = visible_columns();
        double remaining = availableWidth, weight{};
        for (auto const& column : fields)
        {
            auto width = column.Width();
            if (width.GridUnitType == Xaml::GridUnitType::Star)
            {
                weight += std::max(0., width.Value);
                continue;
            }
            double size = width.Value;
            if (width.GridUnitType == Xaml::GridUnitType::Auto)
            {
                Controls::TextBlock sample;
                sample.Text(mux::runtime::item_text(column.Header()));
                sample.Measure({ INFINITY, INFINITY });
                size = 32 + sample.DesiredSize().Width;
            }
            get_self<TableViewColumn>(column)->set_width(size);
            remaining -= column.ActualWidth();
        }
        for (auto const& column : fields)
            if (auto width = column.Width(); width.GridUnitType == Xaml::GridUnitType::Star)
                get_self<TableViewColumn>(column)->set_width(weight > 0 && std::isfinite(remaining) ?
                    std::max(0., remaining) * width.Value / weight : 120);
        auto resize = [&](Tabular::TableViewCellsPanel const& panel)
        {
            auto children = panel.Children();
            for (uint32_t i = 0; i < children.Size() && i < fields.size(); ++i)
                children.GetAt(i).as<Xaml::FrameworkElement>().Width(fields[i].ActualWidth());
        };
        if (auto strip = headers.get()) resize(strip);
        if (auto host = repeater.get())
            for (auto const& element : node(host).children())
                if (auto row = element.try_as<Tabular::TableViewRow>()) resize(get_self<TableViewRow>(row)->cells.get());
        InvalidateMeasure();
    }

    TableView::Size TableView::MeasureOverride(Size const& size)
    {
        if (std::exchange(availableWidth, double(size.Width)) != size.Width) update_columns();
        return Control::MeasureOverride(size);
    }

    Xaml::UIElement TableView::default_content()
    {
        Controls::Grid root;
        Controls::RowDefinition top, body;
        top.Height({ 1, Xaml::GridUnitType::Auto });
        body.Height({ 1, Xaml::GridUnitType::Star });
        root.RowDefinitions().Append(top);
        root.RowDefinitions().Append(body);
        Tabular::TableViewCellsPanel strip;
        Controls::ScrollViewer scroll;
        Controls::ItemsRepeater host;
        Controls::ContentPresenter emptyView;
        host.ItemTemplate(make<RowFactory>(get_weak()));
        host.ElementPrepared([weak = get_weak()](auto const&, Controls::ItemsRepeaterElementPreparedEventArgs const& args)
        {
            auto table = weak.get();
            auto row = args.Element().try_as<Tabular::TableViewRow>();
            if (!table || !row) return;
            auto state = get_self<TableViewRow>(row);
            state->index = args.Index();
            state->selected(table->IsSelected(args.Index()));
            priv::implementation::TableViewTestHooks::notify(row);
            auto alternate = table->AlternatingRowBackground();
            row.Background(args.Index() % 2 && alternate ? alternate : table->RowBackground());
        });
        scroll.HorizontalScrollMode(ScrollMode::Enabled);
        scroll.HorizontalScrollBarVisibility(ScrollBarVisibility::Auto);
        scroll.Content(host);
        Controls::Grid::SetRow(scroll, 1);
        Controls::Grid::SetRow(emptyView, 1);
        root.Children().Append(strip);
        root.Children().Append(scroll);
        root.Children().Append(emptyView);
        headers = strip;
        viewer = scroll;
        repeater = host;
        empty = emptyView;
        rebuild();
        return root;
    }

    void TableView::rebuild()
    {
        auto strip = headers.get();
        auto host = repeater.get();
        if (!strip || !host) return;
        cancel_reorder();
        auto children = strip.Children();
        children.Clear();
        update_columns();
        strip.Visibility(HeadersVisibility() == TableViewHeadersVisibility::Column ?
            Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        for (auto const& column : visible_columns())
        {
            auto state = make_self<TableViewColumnHeader>();
            state->column.set(column);
            auto header = state.as<Tabular::TableViewColumnHeader>();
            header.Width(column.ActualWidth());
            auto style = column.HeaderStyle() ? column.HeaderStyle() : ColumnHeaderStyle();
            if (style) header.Style(style);
            if (auto tip = column.HeaderToolTip()) Controls::ToolTipService::SetToolTip(header, tip);
            header.ContextFlyout(column.HeaderContextFlyout());
            Controls::Grid face;
            Controls::ContentPresenter label;
            label.ContentTemplate(column.HeaderTemplate());
            label.ContentTemplateSelector(column.HeaderTemplateSelector());
            label.Content(column.Header());
            label.Padding({ 8, 6, 26, 6 });
            face.Children().Append(label);
            priv::SortIndicator arrow;
            arrow.Direction(priv::SortIndicatorDirection(column.SortDirection()));
            arrow.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
            arrow.Margin({ 0, 0, 10, 0 });
            face.Children().Append(arrow);
            if (CanUserResizeColumns() && column.CanUserResize())
            {
                priv::ResizeGripper grip;
                grip.Width(8);
                grip.OwnerName(mux::runtime::item_text(column.Header()));
                grip.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
                grip.Background(Media::SolidColorBrush({ 0, 0, 0, 0 }));
                auto initial = std::make_shared<Xaml::GridLength>();
                auto width = std::make_shared<double>();
                grip.DragStarted([weak = make_weak(column), initial, width](auto const&, auto const&)
                {
                    if (auto value = weak.get()) { *initial = value.Width(); *width = value.ActualWidth(); }
                });
                grip.DragDelta([weak = make_weak(column), width](auto const&, auto const& args)
                {
                    if (auto value = weak.get()) value.Width({ std::max(0., *width + args.TotalDelta()), Xaml::GridUnitType::Pixel });
                });
                grip.DragCompleted([weak = make_weak(column), initial](auto const&, auto const& args)
                {
                    if (auto value = weak.get(); value && args.Canceled()) value.Width(*initial);
                });
                grip.Tapped([](auto const&, auto const& args) { args.Handled(true); });
                face.Children().Append(grip);
            }
            header.Content(face);
            header.Tapped([weak = get_weak(), field = make_weak(column)](auto const& sender, auto const& args)
            {
                auto current = sender.template as<Tabular::TableViewColumnHeader>();
                if (std::exchange(get_self<TableViewColumnHeader>(current)->suppressTap, false))
                {
                    args.Handled(true);
                    return;
                }
                auto table = weak.get();
                auto value = field.get();
                if (table && value && table->CanUserSortColumns() && value.CanUserSort())
                    args.Handled(table->ToggleSortDirection(value));
            });
            children.Append(header);
        }
        auto emptyView = empty.get();
        if (emptyView)
        {
            emptyView.ContentTemplate(EmptyTemplate());
            emptyView.Visibility(!displayed().Size() && EmptyTemplate() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        host.ItemsSource(displayed());
    }

    Xaml::UIElement TableView::make_row(Object const& data)
    {
        if (auto group = data.try_as<Tabular::TableViewGroupInfo>())
        {
            Tabular::TableViewGroupHeader header;
            header.DataContext(group);
            get_self<TableViewGroupHeader>(header)->expanded(group.IsExpandable(), group.IsExpanded());
            if (auto blueprint = GroupHeaderTemplate())
            {
                header.ContentTemplate(blueprint);
                header.Content(group);
            }
            else header.Content(box_value(mux::runtime::tabular_pair(L"TableViewGroupHeaderNameFormat",
                L"%1!s! %2!s!", group.KeyText(), group.ItemCountText())));
            header.Tapped([weak = get_weak(), key = make_weak(group)](auto const&, auto const& args)
            {
                auto info = key.get();
                if (auto owner = weak.get(); owner && info && info.IsExpandable())
                {
                    owner->expand(info.Key(), !info.IsExpanded());
                    args.Handled(true);
                }
            });
            return header;
        }
        Tabular::TableViewRow row;
        auto state = get_self<TableViewRow>(row);
        state->table = self().as<Tabular::TableView>();
        Tabular::TableViewCellsPanel cells;
        state->cells.set(cells);
        auto density = Density();
        row.MinHeight(density == TableViewDensity::Compact ? 24 : density == TableViewDensity::Comfortable ? 40 : 32);
        auto lines = GridLinesVisibility();
        bool vertical = lines == TableViewGridLinesVisibility::All || lines == TableViewGridLinesVisibility::Vertical;
        bool horizontal = lines == TableViewGridLinesVisibility::All || lines == TableViewGridLinesVisibility::Horizontal;
        for (auto const& field : visible_columns())
        {
            Controls::Border cell;
            node(cell).peer.set(Tabular::TableViewCellAutomationPeer(cell));
            cell.Width(field.ActualWidth());
            cell.Padding({ 8, 2, 8, 2 });
            if (vertical || horizontal)
            {
                cell.BorderBrush(Media::SolidColorBrush({ 40, 128, 128, 128 }));
                cell.BorderThickness({ 0, 0, vertical ? 1.0 : 0.0, horizontal ? 1.0 : 0.0 });
            }
            cell.ContextFlyout(field.CellContextFlyout());
            if (auto tip = field.CellToolTipBinding()) cell.SetBinding(Controls::ToolTipService::ToolTipProperty(), tip);
            auto element = field.as<Tabular::ITableViewColumnOverrides>().GenerateElementCore(data);
            if (element) cell.Child(element);
            cells.Children().Append(cell);
        }
        row.Tapped([weak = get_weak()](auto const& sender, auto const& args)
        {
            if (auto owner = weak.get())
            {
                auto item = sender.template as<Tabular::TableViewRow>();
                owner->Select(get_self<TableViewRow>(item)->index);
                args.Handled(true);
            }
        });
        return row;
    }

    void TableView::StartBringItemIntoView(int32_t index, Options const& options)
    {
        auto count = int32_t(displayed().Size());
        if (index < 0 || index >= count) throw hresult_invalid_argument();
        ApplyTemplate();
        auto scroll = viewer.get();
        auto host = repeater.get();
        if (!scroll || !host) return;
        auto row = host.GetOrCreateElement(index);
        auto bounds = node(row).layoutSlot;
        double height = bounds.Height > 0 ? bounds.Height : scroll.ExtentHeight() / count;
        double position = bounds.Height > 0 ? bounds.Y : index * height;
        auto ratio = options ? options.VerticalAlignmentRatio() : NAN;
        double offset = scroll.VerticalOffset();
        if (std::isfinite(ratio)) offset = position - (scroll.ViewportHeight() - height) * ratio;
        else if (position < offset) offset = position;
        else if (position + height > offset + scroll.ViewportHeight()) offset = position + height - scroll.ViewportHeight();
        if (options) offset -= options.VerticalOffset();
        scroll.ChangeView(nullptr, offset, nullptr, !options || !options.AnimationDesired());
        InvalidateMeasure();
    }

    void TableView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        auto key = args.Key();
        auto count = int32_t(displayed().Size());
        if (key == Key::Escape) { DeselectAll(); args.Handled(true); return; }
        if (!count || (key != Key::Down && key != Key::Up && key != Key::Home && key != Key::End)) return;
        int step = key == Key::Up || key == Key::End ? -1 : 1;
        auto index = key == Key::Home ? 0 : key == Key::End ? count - 1 : SelectedIndex() + step;
        while (index >= 0 && index < count && displayed().GetAt(index).try_as<Tabular::TableViewGroupInfo>()) index += step;
        if (index < 0 || index >= count) return;
        Select(index);
        StartBringItemIntoView(index, nullptr);
        args.Handled(true);
    }
#else
#include "Controls.Tabular.TableView.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    void TableView::Deselect(int32_t index) { if (IsSelected(index)) DeselectAll(); }

    bool TableView::IsSelected(int32_t index) { return index >= 0 && index == SelectedIndex(); }

    void TableView::StartBringItemIntoView(Object const& item, Options const& options) { StartBringItemIntoView(IndexOf(item), options); }

    void TableView::CollapseGroup(Object const& key) { expand(key, false); }

    void TableView::ExpandGroup(Object const& key) { expand(key, true); }

    void TableView::ExpandAllGroups() { expand(nullptr, true); }

    void TableView::CollapseAllGroups() { expand(nullptr, false); }

    TableView::List TableView::displayed() { return rows.get(); }
}
#endif
