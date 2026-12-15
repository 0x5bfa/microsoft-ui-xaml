// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumn/TableViewColumn.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableViewColumnHeader/TableViewColumnHeader.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/TableView/TableViewColumnReorderedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Private.Controls/TableViewTestHooks/TableViewTestHooks.mux.h"
#endif

#ifdef MUX_PRERELEASE
namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    // The frozen region is the contiguous leading prefix, including hidden columns.
    static size_t prefix(std::vector<Tabular::TableViewColumn> const& order)
    {
        size_t count{};
        while (count < order.size() && order[count].FrozenEdge() == TableViewFrozenEdge::Leading) ++count;
        return count;
    }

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

    void TableViewColumnHeader::OnPointerPressed(PointerArgs const& args)
    {
        suppressTap = false;
        auto value = Column();
        auto owner = value ? get_self<TableViewColumn>(value)->table.get() : nullptr;
        if (!owner || pointer || !owner.CanUserReorderColumns() || !CapturePointer(args.Pointer())) return;
        pointer = args.Pointer().PointerId();
        origin = args.GetCurrentPoint(nullptr).Position().X;
    }

    void TableViewColumnHeader::OnPointerMoved(PointerArgs const& args)
    {
        if (!pointer || pointer != args.Pointer().PointerId()) return;
        auto value = Column();
        auto owner = value ? get_self<TableViewColumn>(value)->table.get() : nullptr;
        if (!owner) return;
        auto table = get_self<TableView>(owner);
        double delta = args.GetCurrentPoint(nullptr).Position().X - origin;
        if (!suppressTap && (std::abs(delta) < 4 || !table->begin_reorder(value))) return;
        suppressTap = true;
        if (table->dragged.get() == value) table->reorder(delta, false);
        args.Handled(true);
    }

    void TableViewColumnHeader::finish(PointerArgs const& args, bool commit)
    {
        if (!pointer || pointer != args.Pointer().PointerId()) return;
        pointer = 0;
        auto value = Column();
        auto owner = value ? get_self<TableViewColumn>(value)->table.get() : nullptr;
        double delta = commit ? args.GetCurrentPoint(nullptr).Position().X - origin : 0;
        ReleasePointerCaptures();
        if (!suppressTap || !owner) return;
        auto table = get_self<TableView>(owner);
        if (table->dragged.get() != value) return;
        args.Handled(true);
        if (commit) table->reorder(delta, true);
        else table->cancel_reorder();
    }
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    namespace grid = winrt::Microsoft::UI::Xaml::Controls::Tabular;

    static grid::implementation::TableView* table_from(TableViewTestHooks::Object const& object)
    {
        auto table = object.try_as<grid::TableView>();
        return table ? get_self<grid::implementation::TableView>(table) : nullptr;
    }

    bool TableViewTestHooks::BeginColumnReorderDrag(Object const& object, Object const& column)
    {
        auto table = table_from(object);
        return table && table->begin_reorder(column.try_as<grid::TableViewColumn>());
    }

    bool TableViewTestHooks::UpdateColumnReorderDrag(Object const& object, double translation)
    {
        auto table = table_from(object);
        return table && table->reorder(translation, false);
    }

    bool TableViewTestHooks::CompleteColumnReorderDrag(Object const& object, double translation)
    {
        auto table = table_from(object);
        return table && table->reorder(translation, true);
    }

    bool TableViewTestHooks::IsColumnReorderDragging(Object const& object)
    {
        auto table = table_from(object);
        return table && table->dragged.get();
    }
}
#endif
