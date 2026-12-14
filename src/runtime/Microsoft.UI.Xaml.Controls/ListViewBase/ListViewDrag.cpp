// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewItem/ListViewItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/GridViewItem/GridViewItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/DragItemsStartingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/DragItemsCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void ListViewItem::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        SelectorItem::OnPointerPressed(e);
        if (auto view = selector.get().try_as<Controls::ListViewBase>(); view && pressed)
            get_self<ListViewBase>(view)->watch_press(view.IndexFromContainer(self()), e);
    }

    void GridViewItem::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        SelectorItem::OnPointerPressed(e);
        if (auto view = selector.get().try_as<Controls::ListViewBase>(); view && pressed)
            get_self<ListViewBase>(view)->watch_press(view.IndexFromContainer(self()), e);
    }

    void ListViewBase::watch_press(int32_t index, Input::PointerRoutedEventArgs const& e)
    {
        if (IsDragSource()) return;
        bool swipe = IsSwipeEnabled() && e.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch;
        pressIndex = CanDragItems() || CanReorderItems() || swipe ? index : -1;
        pressPointer = e.Pointer().PointerId();
        pressPoint = e.GetCurrentPoint(self()).Position();
    }

    bool ListViewBase::grabbed(int32_t index)
    {
        return IsDragSource() && std::find(dragIndices.begin(), dragIndices.end(), index) != dragIndices.end();
    }

    hstring ListViewBase::drop_effect()
    {
        if (!AllowDrop() || !CanReorderItems() || IsGrouping()) return {};
        if (targetIndex < 0) return L"Move";
        if (uint32_t(targetIndex) >= Items().Size()) return L"Move to end";
        return hstring{ L"Move before " } + mux::runtime::item_text(Items().GetAt(targetIndex));
    }

    void ListViewBase::set_drag_count(int32_t count)
    {
        auto row = ContainerFromIndex(dragIndex);
        if (auto list = row.try_as<Controls::ListViewItem>()) get_self<ListViewItem>(list)->drag_count(count);
        else if (auto grid = row.try_as<Controls::GridViewItem>()) get_self<GridViewItem>(grid)->drag_count(count);
    }

    void ListViewBase::begin_drag(int32_t index, Package const& data)
    {
        if (IsDragSource() || !selectable(index) || (!CanDragItems() && !CanReorderItems())) return;
        dragIndex = index;
        dragIndices = selected(index) ? selected_indices() : Indices{ index };
        std::sort(dragIndices.begin(), dragIndices.end());
        auto values = make<mux::runtime::ObjectVector<Object>>();
        for (auto i : dragIndices) values.Append(Items().GetAt(i));
        dragItems.set(values);
        dragData.set(data);
        if (CanDragItems())
        {
            auto args = make_self<DragItemsStartingEventArgs>();
            args->items.set(values);
            args->data.set(data);
            try
            {
                raise<Controls::DragItemsStartingEventHandler>(L"Microsoft.UI.Xaml.Controls.ListViewBase.DragItemsStarting",
                    self(), args.as<Controls::DragItemsStartingEventArgs>());
            }
            catch (...)
            {
                dragItems.set(nullptr);
                dragData.set(nullptr);
                dragIndices.clear();
                dragIndex = -1;
                throw;
            }
            if (args->Cancel() || !values.Size())
            {
                dragItems.set(nullptr);
                dragData.set(nullptr);
                dragIndices.clear();
                dragIndex = -1;
                return;
            }
        }
        set_drag_count(int32_t(values.Size()));
        refresh_containers();
    }

    void ListViewBase::finish_drag(Operation result)
    {
        auto values = dragItems.get();
        if (!values) return;
        dragItems.set(nullptr);
        dragData.set(nullptr);
        set_drag_count(0);
        dragIndices.clear();
        dragIndex = pressIndex = targetIndex = -1;
        refresh_containers();
        if (CanDragItems())
        {
            using Args = Controls::DragItemsCompletedEventArgs;
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::ListViewBase, Args>;
            auto args = make_self<DragItemsCompletedEventArgs>(values.GetView(), result);
            raise<Handler>(L"Microsoft.UI.Xaml.Controls.ListViewBase.DragItemsCompleted",
                self().as<Controls::ListViewBase>(), args.as<Args>());
        }
    }

    int32_t ListViewBase::insertion(Point const& point)
    {
        auto origin = absolute();
        bool across = horizontal();
        if (ItemsPanelRoot().try_as<Controls::ItemsWrapGrid>()) across = !across;
        auto best = INFINITY;
        int32_t target = -1;
        for (size_t i = 0; i < slots.size(); ++i)
        {
            if (!slots[i]) continue;
            auto r = node(slots[i]->container.get().as<Visual>()).absolute();
            auto x = point.X + origin.X - r.X - r.Width / 2;
            auto y = point.Y + origin.Y - r.Y - r.Height / 2;
            auto distance = x * x + y * y;
            if (distance >= best) continue;
            best = distance;
            bool after = across ? x > 0 : y > 0;
            if (across && FlowDirection() == Xaml::FlowDirection::RightToLeft) after = !after;
            target = int32_t(i) + int(after);
        }
        return target;
    }

    bool ListViewBase::reorder(Indices moving, int32_t target)
    {
        auto count = int32_t(Items().Size());
        if (reordering || !CanReorderItems() || IsGrouping() || target < 0 || target > count || moving.empty()) return false;
        auto source = ItemsSource();
        auto values = source ? source.try_as<Vector>() : Items().as<Vector>();
        if (!values || values.Size() != uint32_t(count)) return false;
        if (auto shape = source.try_as<Data::ICollectionViewShaping>())
            if (shape.Filter() || shape.CustomSort() || (shape.SortDescriptions() && shape.SortDescriptions().Size()) ||
                (shape.GroupDescriptions() && shape.GroupDescriptions().Size())) return false;
        std::sort(moving.begin(), moving.end());
        if (moving.front() < 0 || moving.back() >= count) return false;
        Indices order;
        for (int32_t i = 0; i <= count; ++i)
        {
            if (i == target) order.insert(order.end(), moving.begin(), moving.end());
            if (i < count && !std::binary_search(moving.begin(), moving.end(), i)) order.push_back(i);
        }
        if (std::is_sorted(order.begin(), order.end())) return false;
        Values reordered;
        Indices map(count);
        for (int32_t i = 0; i < count; ++i)
        {
            map[order[i]] = i;
            reordered.push_back(values.GetAt(order[i]));
        }
        auto selection = selected_indices();
        for (auto& i : selection) i = map[i];
        auto focus = focusedIndex < 0 || focusedIndex >= count ? -1 : map[focusedIndex];
        reordering = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ reordering };
        values.ReplaceAll(reordered);
        Media::Animation::implementation::Transition::items_reordered(
            self().as<Controls::ItemsControl>(), uint32_t(moving.size()));
        if (source && !source.try_as<Observable>() && !source.try_as<Interop::INotifyCollectionChanged>())
            get_self<ItemCollection>(Items())->synchronize(reordered, true);
        // A collection observer can replace or edit the source during ReplaceAll.
        if (source != ItemsSource() || int32_t(Items().Size()) != count) return true;
        for (int32_t i = 0; i < count; ++i)
            if (!mux::runtime::same_item(Items().GetAt(i), reordered[i])) return true;
        focusedIndex = focus;
        apply_selection(std::move(selection));
        return true;
    }

    void ListViewBase::OnPointerMoved(Input::PointerRoutedEventArgs const& e)
    {
        if (!IsEnabled() || e.Handled() || pressPointer != e.Pointer().PointerId() ||
            (pressIndex < 0 && !IsDragSource())) return;
        auto point = e.GetCurrentPoint(self());
        if (!point.Properties().IsLeftButtonPressed()) { pressIndex = -1; return; }
        auto position = point.Position();
        if (!IsDragSource())
        {
            auto dx = position.X - pressPoint.X, dy = position.Y - pressPoint.Y;
            if (std::abs(dx) < GetSystemMetrics(SM_CXDRAG) && std::abs(dy) < GetSystemMetrics(SM_CYDRAG)) return;
            if (!CanReorderItems() && !CanDragItems())
            {
                if (IsSwipeEnabled() && e.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch &&
                    SelectionMode() != Mode::None && std::abs(horizontal() ? dy : dx) >= 32)
                {
                    auto index = std::exchange(pressIndex, -1);
                    if (auto row = ContainerFromIndex(index).try_as<Row>())
                        get_self<Primitives::implementation::SelectorItem>(row)->OnPointerCaptureLost(e);
                    set_selected(index, !selected(index));
                    e.Handled(true);
                }
                return;
            }
            auto index = std::exchange(pressIndex, -1);
            begin_drag(index, Package{});
            if (!IsDragSource()) return;
            if (!CapturePointer(e.Pointer())) { finish_drag(Operation::None); return; }
            if (auto row = ContainerFromIndex(index).try_as<Row>())
                get_self<Primitives::implementation::SelectorItem>(row)->OnPointerCaptureLost(e);
        }
        targetIndex = insertion(position);
        if (auto scroll = viewer.get())
        {
            auto edge = horizontal() ? position.X : position.Y;
            auto limit = horizontal() ? scroll.ViewportWidth() : scroll.ViewportHeight();
            double delta = edge < 24 ? -16 : edge > limit - 24 ? 16 : 0;
            if (horizontal() && delta) scroll.ScrollToHorizontalOffset(scroll.HorizontalOffset() + delta);
            else if (delta) scroll.ScrollToVerticalOffset(scroll.VerticalOffset() + delta);
        }
        e.Handled(true);
    }

    void ListViewBase::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (pressPointer != e.Pointer().PointerId()) return;
        pressIndex = -1;
        if (!IsDragSource()) return;
        auto position = e.GetCurrentPoint(self()).Position();
        bool inside = position.X >= 0 && position.Y >= 0 && position.X <= RenderSize().Width && position.Y <= RenderSize().Height;
        bool moved = inside && AllowDrop() && reorder(dragIndices, insertion(position));
        finish_drag(moved ? Operation::Move : Operation::None);
        ReleasePointerCapture(e.Pointer());
        e.Handled(true);
    }

    void ListViewBase::OnPointerCanceled(Input::PointerRoutedEventArgs const&)
    {
        pressIndex = -1;
        finish_drag(Operation::None);
    }

    void ListViewBase::OnPointerCaptureLost(Input::PointerRoutedEventArgs const& e)
    {
        if (e.OriginalSource() == self()) OnPointerCanceled(e);
    }

    void ListViewBase::OnDragOver(Xaml::DragEventArgs const& e)
    {
        if (!IsDragSource() || !CanReorderItems() || !AllowDrop() || IsGrouping()) return;
        targetIndex = insertion(e.GetPosition(self()));
        e.AcceptedOperation(Operation::Move);
        e.Handled(true);
    }

    void ListViewBase::OnDrop(Xaml::DragEventArgs const& e)
    {
        if (!IsDragSource() || !AllowDrop()) return;
        auto moved = reorder(dragIndices, insertion(e.GetPosition(self())));
        e.AcceptedOperation(moved ? Operation::Move : Operation::None);
        e.Handled(true);
        finish_drag(e.AcceptedOperation());
    }
}
