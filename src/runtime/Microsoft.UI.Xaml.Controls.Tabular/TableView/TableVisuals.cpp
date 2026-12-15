// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#include "runtime/Microsoft.UI.Xaml/DataTemplate/DataTemplate.mux.h"
#include "runtime/winrt/Host.h"
#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeader/TableViewColumnHeader.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewGroupHeader/TableViewGroupHeader.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewRow/TableViewRow.mux.h"
#include "runtime/Microsoft.UI.Private.Controls/TableViewTestHooks/TableViewTestHooks.mux.h"
#endif

#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml/Resources/TabularStrings.h"
#include <winrt/Microsoft.UI.Private.Controls.h>

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    namespace priv = winrt::Microsoft::UI::Private::Controls;

    struct RowFactory : winrt::implements<RowFactory, Xaml::IElementFactory>
    {
        explicit RowFactory(weak_ref<TableView> table) : owner(table) {}
        Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const& args)
        {
            if (auto table = owner.get()) return table->make_row(args.Data());
            throw hresult_error(RO_E_CLOSED);
        }
        void RecycleElement(Xaml::ElementFactoryRecycleArgs const& args)
        {
            Xaml::implementation::DataTemplate::recycle(args);
        }
        weak_ref<TableView> owner;
    };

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
}
#endif
