// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_LISTVIEWDRAG)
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
#elif defined(WINUI_XAML_FROM_LISTVIEWSELECTION_1)
    bool ListViewBase::multiple()
    {
        auto mode = SelectionMode();
        return mode == Mode::Multiple || mode == Mode::Extended;
    }

    ListViewBase::Ranges ListViewBase::SelectedRanges()
    {
        if (auto source = ItemsSource().try_as<Data::ISelectionInfo>()) return source.GetSelectedRanges();
        auto sorted = selected_indices();
        std::sort(sorted.begin(), sorted.end());
        std::vector<Range> ranges;
        for (size_t i = 0; i < sorted.size();)
        {
            auto first = i++;
            while (i < sorted.size() && sorted[i] == sorted[i - 1] + 1) ++i;
            ranges.emplace_back(sorted[first], uint32_t(i - first));
        }
        return single_threaded_vector<Range>(std::move(ranges)).GetView();
    }

    void ListViewBase::read_selection(Data::ISelectionInfo const& source)
    {
        if (readingSelection || changing) return;
        readingSelection = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ readingSelection };
        Indices next;
        auto count = Items().Size();
        if (auto ranges = source.GetSelectedRanges())
            for (auto const& range : ranges)
            {
                auto first = uint32_t(range.FirstIndex());
                if (first >= count) continue;
                auto end = first + std::min(range.Length(), count - first);
                for (auto index = first; index < end; ++index) next.push_back(int32_t(index));
            }
        std::sort(next.begin(), next.end());
        next.erase(std::unique(next.begin(), next.end()), next.end());
        apply_selection(std::move(next));
    }

    void ListViewBase::SelectAll()
    {
        change_range(Range(0, Items().Size()), true, false);
    }

    void ListViewBase::change_range(Range const& range, bool select, bool clear)
    {
        if (!range) throw hresult_invalid_argument();
        auto count = Items().Size();
        if (auto source = ItemsSource().try_as<Data::ISelectionInfo>())
        {
            if (clear && count) source.DeselectRange(Range(0, count));
            if (select) source.SelectRange(range);
            else source.DeselectRange(range);
            read_selection(source);
            return;
        }
        if (select && !multiple()) throw hresult_error(HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED));
        auto first = uint32_t(range.FirstIndex());
        if (first >= count || !range.Length()) return;
        auto limit = first + std::min(range.Length(), count - first);
        Indices next;
        std::set<int32_t> retained;
        if (!clear)
            for (auto index : selected_indices())
                if (select || uint32_t(index) < first || uint32_t(index) >= limit)
                {
                    next.push_back(index);
                    retained.insert(index);
                }
        if (select)
            for (auto i = first; i < limit; ++i)
                if (!retained.contains(int32_t(i))) next.push_back(int32_t(i));
        apply_selection(std::move(next));
    }

    void ListViewBase::range_to(int32_t index)
    {
        if (anchor < 0) anchor = std::max(0, SelectedIndex());
        bool extended = SelectionMode() == Mode::Extended;
        auto range = Range(std::min(anchor, index), uint32_t(std::abs(index - anchor)) + 1);
        change_range(range, extended || selected(anchor), extended);
    }

    void ListViewBase::selection_changed(int32_t previous, int32_t current)
    {
        if (reordering || SelectionMode() == Mode::None || current < 0) return;
        if (previous < 0 || !multiple())
        {
            focusedIndex = current;
            bring(current, Alignment::Default);
        }
    }

    void ListViewBase::activate(int32_t index, bool pointer)
    {
        if (!selectable(index) || IsDragSource()) return;
        auto row = ContainerFromIndex(index);
        auto mode = SelectionMode();
        focus_item(index, pointer ? Xaml::FocusState::Pointer : Xaml::FocusState::Keyboard);
        if (auto zoom = SemanticZoomOwner(); zoom && !IsZoomedInView())
        {
            if (zoom.CanChangeViews()) zoom.IsZoomedInViewActive(true);
            return;
        }
        if (IsItemClickEnabled() || mode != Mode::None)
            Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
        if (IsItemClickEnabled())
        {
            if (row) index = IndexFromContainer(row);
            if (index < 0 || uint32_t(index) >= Items().Size()) return;
            auto item = Items().GetAt(index);
            auto args = make_self<ItemClickEventArgs>();
            args->original.set(self());
            args->clicked.set(item == row && row.try_as<Controls::ContentControl>() ?
                row.as<Controls::ContentControl>().Content() : item);
            raise<Controls::ItemClickEventHandler>(L"Microsoft.UI.Xaml.Controls.ListViewBase.ItemClick",
                self(), args.as<Controls::ItemClickEventArgs>());
            // A handler may move focus, replace the source or clear the entire collection.
            index = row ? IndexFromContainer(row) : index_of(item);
            if (index < 0 || Items().GetAt(index) != item) return;
        }
        if (mode == Mode::None || SelectionMode() == Mode::None) return;
        if (multiple() && (GetKeyState(VK_SHIFT) & 0x8000)) { range_to(index); return; }
        if (multiple()) anchor = index;
        bool toggle = SelectionMode() == Mode::Multiple || (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (auto source = ItemsSource().try_as<Data::ISelectionInfo>())
            change_range(Range(index, 1), !toggle || !source.IsSelected(index), !toggle || !multiple());
        else if (toggle) set_selected(index, !selected(index));
        else select_only(index);
    }

    void ListViewBase::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        Selector::OnGotFocus(args);
        if (args.OriginalSource() != self() || FocusState() == Xaml::FocusState::Unfocused) return;
        auto index = focusedIndex >= 0 ? focusedIndex : SelectedIndex();
        if (index < 0) index = std::max(0, first_visible());
        if (selectable(index)) focus_item(index, FocusState());
    }

    int32_t ListViewBase::adjacent(Key key, int32_t current)
    {
        if (current < 0 || !ItemsPanelRoot().try_as<Controls::ItemsWrapGrid>()) return navigate(key, current);
        bool across = horizontal();
        bool perpendicular = across ? (key == Key::Left || key == Key::Right) : (key == Key::Up || key == Key::Down);
        if (!perpendicular) return navigate(key, current);
        auto row = ContainerFromIndex(current).try_as<Visual>();
        if (!row) return navigate(key, current);
        auto origin = node(row).absolute();
        bool backwards = key == Key::Up || (key != Key::Down && ((key == Key::Left) !=
            (FlowDirection() == Xaml::FlowDirection::RightToLeft)));
        auto best = INFINITY;
        int32_t target = -1;
        for (size_t i = 0; i < slots.size(); ++i)
        {
            if (!slots[i] || !selectable(int32_t(i))) continue;
            auto r = node(slots[i]->container.get().as<Visual>()).absolute();
            float primary = across ? r.X - origin.X : r.Y - origin.Y;
            float secondary = across ? r.Y - origin.Y : r.X - origin.X;
            if ((backwards ? -primary : primary) <= 0) continue;
            float distance = std::abs(primary) + 2 * std::abs(secondary);
            if (distance < best) { target = int32_t(i); best = distance; }
        }
        if (target < 0)
        {
            auto scroll = viewer.get();
            if (!scroll) return -1;
            auto span = across ? scroll.ViewportHeight() : scroll.ViewportWidth();
            auto cell = across ? origin.Height : origin.Width;
            auto step = cell > 0 ? std::max(1, int32_t(span / cell)) : 1;
            target = current + (backwards ? -step : step);
        }
        return selectable(target) ? target : -1;
    }
#elif defined(WINUI_XAML_FROM_LISTVIEWSELECTION_2)
    void ListViewBase::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !IsEnabled()) return;
        auto key = args.Key();
        bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        if (key == Key::A && ctrl && multiple())
        {
            if (selected_indices().size() == Items().Size()) DeselectRange(Range(0, Items().Size()));
            else SelectAll();
        }
        else if (key == Key::Escape && IsDragSource()) finish_drag(Operation::None);
        else if (key == Key::Space || key == Key::Enter || key == Key::GamepadA)
        {
            if (GetKeyState(VK_MENU) & 0x8000) return;
            auto index = IndexFromContainer(args.OriginalSource().try_as<Container>());
            if (index < 0) index = focusedIndex;
            if (index < 0) return;
            activate(index, false);
        }
        else
        {
            auto index = adjacent(key, focusedIndex);
            if (index < 0 || index == focusedIndex) return;
            if (CanReorderItems() && (ReorderMode() == ListViewReorderMode::Enabled || (ctrl && shift)) && focusedIndex >= 0)
            {
                auto moving = selected(focusedIndex) ? selected_indices() : Indices{ focusedIndex };
                if (!reorder(std::move(moving), index + int(index > focusedIndex))) return;
            }
            else if (SelectionMode() == Mode::Extended && shift) range_to(index);
            else if (!ctrl && (SelectionMode() == Mode::Extended ||
                (SelectionMode() == Mode::Single && SingleSelectionFollowsFocus())))
            {
                anchor = index;
                select_only(index);
            }
            if (!ContainerFromIndex(index))
            {
                bring(index, Alignment::Default);
                UpdateLayout();
            }
            focus_item(index, Xaml::FocusState::Keyboard);
        }
        args.Handled(true);
    }

    void ListViewBase::update_state(bool transitions)
    {
        if (!Template()) return;
        auto control = self().as<Controls::Control>();
        Xaml::VisualStateManager::GoToState(control, IsEnabled() ? L"Normal" : L"Disabled", transitions);
        Xaml::VisualStateManager::GoToState(control, active ? L"Focused" : L"Unfocused", transitions);
        Xaml::VisualStateManager::GoToState(control,
            ReorderMode() == ListViewReorderMode::Enabled ? L"ReorderEnabled" : L"ReorderDisabled", transitions);
    }
#elif defined(WINUI_XAML_FROM_LISTVIEWVIEWPORT)
    int32_t ListViewBase::first_visible()
    {
        auto target = ItemsPanelRoot();
        if (auto stack = target.try_as<Controls::ItemsStackPanel>()) return stack.FirstVisibleIndex();
        if (auto wrap = target.try_as<Controls::ItemsWrapGrid>()) return wrap.FirstVisibleIndex();
        auto scroll = viewer.get();
        if (!scroll) return Items().Size() ? 0 : -1;
        auto viewport = node(scroll).absolute();
        for (size_t i = 0; i < slots.size(); ++i)
            if (slots[i])
            {
                auto r = node(slots[i]->container.get().as<Visual>()).absolute();
                if (r.X + r.Width > viewport.X && r.Y + r.Height > viewport.Y &&
                    r.X < viewport.X + viewport.Width && r.Y < viewport.Y + viewport.Height) return int32_t(i);
            }
        return -1;
    }

    ListViewBase::Visual ListViewBase::location(Object const& item)
    {
        if (auto row = ContainerFromItem(item).try_as<Visual>()) return row;
        auto group = item.try_as<Data::ICollectionViewGroup>();
        auto value = group ? group.Group() : item;
        for (auto const& entry : groupRows)
            if (auto header = entry.header.get(); header && mux::runtime::same_item(header.Content(), value)) return header;
        if (auto host = presenter.get())
        {
            auto parts = get_self<ItemsPresenter>(host)->children();
            if (!parts.empty() && item && item == Header()) return parts.front();
            if (!parts.empty() && item && item == Footer()) return parts.back();
        }
        return nullptr;
    }

    void ListViewBase::align(Visual const& element, double offset)
    {
        auto scroll = viewer.get();
        if (!scroll || !element) return;
        auto r = node(element).absolute();
        auto viewport = node(scroll).absolute();
        if (horizontal()) scroll.ChangeView(scroll.HorizontalOffset() + r.X - viewport.X + offset, nullptr, nullptr, true);
        else scroll.ChangeView(nullptr, scroll.VerticalOffset() + r.Y - viewport.Y + offset, nullptr, true);
    }

    void ListViewBase::ScrollIntoView(Object const& item, Alignment alignment)
    {
        if (!item) return;
        auto index = index_of(item);
        if (index >= 0) bring(index, alignment);
        else if (auto target = location(item)) align(target, 0);
        else if (!panel.get())
        {
            pendingItemScroll.set(item);
            pendingAlignment = alignment;
            InvalidateArrange();
        }
    }

    void ListViewBase::bring(int32_t index, Alignment alignment)
    {
        if (index < 0 || uint32_t(index) >= Items().Size()) return;
        auto row = ContainerFromIndex(index).try_as<Visual>();
        auto scroll = viewer.get();
        if (row && scroll && row.RenderSize().Height > 0 && row.RenderSize().Width > 0)
        {
            pendingIndexScroll = -1;
            if (alignment == Alignment::Leading) align(row, 0);
            else scroll_to(index);
            return;
        }
        pendingIndexScroll = index;
        pendingAlignment = alignment;
        if (scroll && !row)
        {
            // Estimate a virtualized row's offset and refine it against the next
            // realized range. The final alignment uses the actual container bounds.
            bool across = horizontal();
            double extent = across ? scroll.ExtentWidth() : scroll.ExtentHeight();
            double viewport = across ? scroll.ViewportWidth() : scroll.ViewportHeight();
            double offset = across ? scroll.HorizontalOffset() : scroll.VerticalOffset();
            int32_t first = first_visible();
            double position = extent * index / Items().Size();
            if (first >= 0 && visibleEnd >= first && visibleStart == first)
            {
                auto step = viewport / (visibleEnd - first + 1);
                position = offset + (index - first) * step;
            }
            if (extent > viewport && viewport > 0)
            {
                if (across) scroll.ChangeView(position, nullptr, nullptr, true);
                else scroll.ChangeView(nullptr, position, nullptr, true);
            }
        }
        if (!arranging) InvalidateArrange();
    }

    ListViewBase::Size ListViewBase::ArrangeOverride(Size const& size)
    {
        auto result = Selector::ArrangeOverride(size);
        if (auto item = pendingItemScroll.get())
        {
            pendingItemScroll.set(nullptr);
            ScrollIntoView(item, pendingAlignment);
        }
        if (pendingIndexScroll >= 0) bring(pendingIndexScroll, pendingAlignment);
        if (restoredOffset) apply_restored_scroll();
        viewport_changed();
        return result;
    }

    void ListViewBase::restore_scroll(Object const& value, bool header, bool footer, double offset)
    {
        restoredItem.set(value);
        restoredOffset = offset;
        restoreHeader = header;
        restoreFooter = footer;
        if (value) ScrollIntoView(value, Alignment::Leading);
        InvalidateArrange();
        if (ItemsPanelRoot() && !arranging && !measuring) UpdateLayout();
    }

    void ListViewBase::apply_restored_scroll()
    {
        auto host = presenter.get();
        auto scroll = viewer.get();
        if (!host || !scroll) return;
        auto offset = *restoredOffset;
        Visual target{ nullptr };
        if (restoreHeader || restoreFooter)
        {
            auto parts = get_self<ItemsPresenter>(host)->children();
            if (parts.size() != 3) return;
            target = restoreHeader ? parts.front() : parts.back();
        }
        else
        {
            auto item = restoredItem.get();
            target = location(item);
            if (!target && index_of(item) >= 0) return;
            auto stack = ItemsPanelRoot().try_as<Controls::ItemsStackPanel>();
            if (stack && stack.ItemsUpdatingScrollMode() == Controls::ItemsUpdatingScrollMode::KeepLastItemInView)
                offset -= horizontal() ? scroll.ViewportWidth() : scroll.ViewportHeight();
        }
        restoredOffset.reset();
        restoredItem.set(nullptr);
        if (target) align(target, offset);
    }

    void ListViewBase::viewport_changed()
    {
        auto target = ItemsPanelRoot();
        int32_t first = first_visible(), last = int32_t(Items().Size()) - 1;
        int32_t start = 0, end = last;
        auto read = [&](auto const& host)
        {
            last = host.LastVisibleIndex();
            start = host.FirstCacheIndex();
            end = host.LastCacheIndex();
        };
        if (auto stack = target.try_as<Controls::ItemsStackPanel>()) read(stack);
        else if (auto wrap = target.try_as<Controls::ItemsWrapGrid>()) read(wrap);
        bool changed = first != visibleStart || last != visibleEnd || start != cacheStart || end != cacheEnd;
        visibleStart = first;
        visibleEnd = last;
        cacheStart = start;
        cacheEnd = end;
        auto source = ItemsSource();
        if (changed && first >= 0 && last >= first)
            if (auto ranges = source.try_as<Data::IItemsRangeInfo>())
            {
                auto tracked = single_threaded_vector<Range>();
                if (start >= 0 && end >= start) tracked.Append(Range(start, uint32_t(end - start + 1)));
                if (focusedIndex >= 0 && (focusedIndex < start || focusedIndex > end)) tracked.Append(Range(focusedIndex, 1));
                ranges.RangesChanged(Range(first, uint32_t(last - first + 1)), tracked.GetView());
            }
        if (loading || viewChanging || IncrementalLoadingTrigger() != Controls::IncrementalLoadingTrigger::Edge) return;
        auto loader = source.try_as<Data::ISupportIncrementalLoading>();
        if (!loader || !loader.HasMoreItems()) return;
        auto page = std::max(1, last - first + 1);
        auto remaining = int32_t(Items().Size()) - last - 1;
        if (remaining <= IncrementalLoadingThreshold() * page)
        {
            auto operation = LoadMoreItemsAsync();
            if (loading) pendingLoadMore.set(operation);
        }
    }

    ListViewBase::Load ListViewBase::LoadMoreItemsAsync()
    {
        auto source = ItemsSource().try_as<Data::ISupportIncrementalLoading>();
        if (!source || !source.HasMoreItems() || loading) co_return Data::LoadMoreItemsResult{};
        auto lifetime = get_strong();
        auto page = std::max(1, visibleEnd - visibleStart + 1);
        auto requested = DataFetchSize() * page;
        uint32_t count = requested > 1 ? uint32_t(std::min(requested, double(UINT32_MAX))) : 1u;
        loading = true;
        try
        {
            auto result = co_await source.LoadMoreItemsAsync(count);
            if (source == ItemsSource())
            {
                loading = false;
                pendingLoadMore.set(nullptr);
                if (result.Count) InvalidateMeasure();
            }
            co_return result;
        }
        catch (...)
        {
            if (source == ItemsSource())
            {
                loading = false;
                pendingLoadMore.set(nullptr);
            }
            throw;
        }
    }

    ListViewBase::Visual ListViewBase::animation_target(Object const& item, hstring const& name)
    {
        auto row = ContainerFromItem(item).try_as<Controls::ContentControl>();
        auto content = row ? row.ContentTemplateRoot().try_as<Element>() : nullptr;
        if (!content) return nullptr;
        return content.FindName(name).try_as<Visual>();
    }

    ListViewBase::Animation ListViewBase::PrepareConnectedAnimation(hstring const& key, Object const& item, hstring const& name)
    {
        auto target = animation_target(item, name);
        if (!target) throw hresult_invalid_argument();
        return Media::Animation::ConnectedAnimationService::GetForCurrentView().PrepareToAnimate(key, target);
    }

    winrt::Windows::Foundation::IAsyncOperation<bool> ListViewBase::TryStartConnectedAnimationAsync(
        Animation animation, Object item, hstring name)
    {
        if (!animation) throw hresult_invalid_argument();
        if (index_of(item) < 0) co_return false;
        auto lifetime = get_strong();
        ScrollIntoView(item);
        for (int pass = 0; pass < 3; ++pass)
        {
            UpdateLayout();
            if (auto target = animation_target(item, name)) co_return animation.TryStart(target);
            if (!DispatcherQueue() || pass == 2) break;
            struct NextLayout
            {
                UI::Dispatching::DispatcherQueue queue;
                bool await_ready() const noexcept { return false; }
                bool await_suspend(std::coroutine_handle<> continuation) const
                {
                    return queue.TryEnqueue([continuation] { continuation.resume(); });
                }
                void await_resume() const noexcept {}
            };
            co_await NextLayout{ DispatcherQueue() };
        }
        co_return false;
    }

    void ListViewBase::InitializeViewChange()
    {
        viewChanging = true;
        zoomFocus = FocusState();
        if (zoomFocus == Xaml::FocusState::Unfocused && active) zoomFocus = Xaml::FocusState::Keyboard;
    }

    void ListViewBase::CompleteViewChange()
    {
        viewChanging = false;
        InvalidateMeasure();
    }

    void ListViewBase::MakeVisible(Location const& item)
    {
        if (!item) throw hresult_invalid_argument();
        if (item.Item()) ScrollIntoView(item.Item(), Alignment::Leading);
        else if (auto scroll = viewer.get())
        {
            auto bounds = item.Bounds();
            scroll.ChangeView(double(bounds.X), double(bounds.Y), nullptr, true);
        }
    }

    void ListViewBase::StartViewChangeFrom(Location const& source, Location const& destination)
    {
        if (!source || !destination) throw hresult_invalid_argument();
        if (!source.Item())
        {
            auto index = focusedIndex >= 0 && active ? focusedIndex : first_visible();
            if (index >= 0 && uint32_t(index) < Items().Size()) source.Item(Items().GetAt(index));
        }
        auto value = source.Item();
        if (auto target = location(value))
        {
            auto bounds = node(target).absolute();
            auto origin = absolute();
            bounds.X -= origin.X;
            bounds.Y -= origin.Y;
            source.Bounds(bounds);
        }
        if (destination.Item() || !value) return;
        if (IsZoomedInView())
        {
            auto index = index_of(value);
            auto view = ItemsSource().try_as<Data::ICollectionView>();
            auto groups = view ? view.CollectionGroups() : nullptr;
            if (groups)
            {
                int32_t first{};
                for (auto const& entry : groups)
                {
                    auto group = entry.as<Data::ICollectionViewGroup>();
                    auto count = int32_t(group.GroupItems().Size());
                    if ((index >= first && index - first < count) || mux::runtime::same_item(group.Group(), value))
                    {
                        destination.Item(entry);
                        return;
                    }
                    first += count;
                }
            }
        }
        else if (auto group = value.try_as<Data::ICollectionViewGroup>())
        {
            auto items = group.GroupItems();
            destination.Item(items.Size() ? items.GetAt(0) : group.Group());
            return;
        }
        destination.Item(value);
    }

    void ListViewBase::StartViewChangeTo(Location const&, Location const& destination)
    {
        viewChanging = true;
        if (destination) MakeVisible(destination);
    }

    void ListViewBase::CompleteViewChangeFrom(Location const&, Location const&)
    {
        IsActiveView(false);
        selection_active(false);
    }

    void ListViewBase::CompleteViewChangeTo(Location const&, Location const& destination)
    {
        IsActiveView(true);
        if (!destination) return;
        MakeVisible(destination);
        if (zoomFocus != Xaml::FocusState::Unfocused)
            if (auto target = location(destination.Item())) target.Focus(zoomFocus);
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsPresenter/ItemsPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsPanelTemplate/ItemsPanelTemplate.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ChoosingItemContainerEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ChoosingGroupHeaderContainerEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ContainerContentChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBaseHeaderItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/SelectorItem/SelectorItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using ContentArgs = Controls::ContainerContentChangingEventArgs;
    using ContentImpl = implementation::ContainerContentChangingEventArgs;
    using List = Controls::ListViewBase;
    template<class Args> using ListHandler = winrt::Windows::Foundation::TypedEventHandler<List, Args>;

    ListViewBase::Peer ListViewBase::OnCreateAutomationPeer()
    {
        return Automation::Peers::ListViewBaseAutomationPeer(self().as<List>());
    }

    ListViewBase::Visual ListViewBase::default_content()
    {
        Controls::ScrollViewer scroll;
        scroll.Name(L"ScrollViewer");
        scroll.IsTabStop(false);
        Controls::ItemsPresenter host;
        host.Name(L"ItemsPresenter");
        viewer = scroll;
        template_binding(host, Controls::ItemsPresenter::HeaderProperty(), HeaderProperty());
        template_binding(host, Controls::ItemsPresenter::HeaderTemplateProperty(), HeaderTemplateProperty());
        template_binding(host, Controls::ItemsPresenter::HeaderTransitionsProperty(), HeaderTransitionsProperty());
        template_binding(host, Controls::ItemsPresenter::FooterProperty(), FooterProperty());
        template_binding(host, Controls::ItemsPresenter::FooterTemplateProperty(), FooterTemplateProperty());
        template_binding(host, Controls::ItemsPresenter::FooterTransitionsProperty(), FooterTransitionsProperty());
        bind_presenter(host);
        bool across = horizontal();
        scroll.HorizontalScrollMode(across ? ScrollMode::Enabled : ScrollMode::Disabled);
        scroll.VerticalScrollMode(across ? ScrollMode::Disabled : ScrollMode::Enabled);
        scroll.HorizontalScrollBarVisibility(across ? ScrollBarVisibility::Auto : ScrollBarVisibility::Disabled);
        scroll.VerticalScrollBarVisibility(across ? ScrollBarVisibility::Disabled : ScrollBarVisibility::Auto);
        scroll.Content(host);
        return scroll;
    }

    void ListViewBase::OnApplyTemplate()
    {
        Selector::OnApplyTemplate();
        if (!watchingDrag)
        {
            watchingDrag = true;
            DragStarting([weak = get_weak()](auto const&, Xaml::DragStartingEventArgs const& e)
            {
                if (auto view = weak.get(); view && !view->IsDragSource() && !e.Cancel())
                {
                    auto index = view->IndexFromContainer(e.OriginalSource().try_as<Container>());
                    if (index < 0) index = view->pressIndex;
                    if (index < 0) return;
                    view->begin_drag(index, e.Data());
                    if (!view->IsDragSource()) e.Cancel(true);
                }
            });
            DropCompleted([weak = get_weak()](auto const&, Xaml::DropCompletedEventArgs const& e)
            {
                if (auto view = weak.get()) view->finish_drag(e.DropResult());
            });
        }
        if (!Template()) return;
        auto scroll = GetTemplateChild(L"ScrollViewer").try_as<Controls::ScrollViewer>();
        auto host = GetTemplateChild(L"ItemsPresenter").try_as<Controls::ItemsPresenter>();
        if (!scroll) scroll = visual.get().try_as<Controls::ScrollViewer>();
        if (!host && scroll) host = scroll.Content().try_as<Controls::ItemsPresenter>();
        if (!host) host = visual.get().try_as<Controls::ItemsPresenter>();
        viewer = scroll;
        if (host) bind_presenter(host);
    }

    void ListViewBase::bind_presenter(Controls::ItemsPresenter const& host)
    {
        if (presenter.get() == host && panel.get()) return;
        clear_slots();
        Controls::Panel target{ nullptr };
        if (auto blueprint = ItemsPanel())
            if (auto& build = get_self<ItemsPanelTemplate>(blueprint)->build) target = build();
        if (!target) target = new_panel();
        presenter = host;
        panel.set(target);
        get_self<ItemsPresenter>(host)->attach(target);
        refresh_items();
    }

    bool ListViewBase::horizontal()
    {
        if (auto host = presenter.get()) return get_self<ItemsPresenter>(host)->orientation() == Controls::Orientation::Horizontal;
        return false;
    }

    void ListViewBase::replaced(Property const& key, Object const& old, Object const& value)
    {
        if (&key == &ItemsPanelDescriptor && applied)
        {
            if (auto host = presenter.get())
            {
                clear_slots();
                panel.set(nullptr);
                bind_presenter(host);
                if (auto scroll = viewer.get(); scroll && !Template())
                {
                    bool across = horizontal();
                    scroll.HorizontalScrollMode(across ? ScrollMode::Enabled : ScrollMode::Disabled);
                    scroll.VerticalScrollMode(across ? ScrollMode::Disabled : ScrollMode::Enabled);
                    scroll.HorizontalScrollBarVisibility(across ? ScrollBarVisibility::Auto : ScrollBarVisibility::Disabled);
                    scroll.VerticalScrollBarVisibility(across ? ScrollBarVisibility::Disabled : ScrollBarVisibility::Auto);
                }
                return;
            }
        }
        if (&key == &TemplateDescriptor)
        {
            clear_slots();
            panel.set(nullptr);
            presenter = {};
            viewer = {};
        }
        if (&key == &ItemsSourceDescriptor)
        {
            pendingLoadMore.set(nullptr);
            loading = false;
            visibleStart = visibleEnd = cacheStart = cacheEnd = -1;
        }
        Selector::replaced(key, old, value);
        if (&key == &SelectionModeDescriptor)
        {
            anchor = -1;
            if (SelectionMode() == Mode::None) select_only(-1);
            else if (!multiple() && SelectedIndex() >= 0) select_only(SelectedIndex());
        }
        if (&key == &SelectionModeDescriptor || &key == &IsMultiSelectCheckBoxEnabledDescriptor ||
            &key == &CanReorderItemsDescriptor || &key == &ReorderModeDescriptor || &key == &IsEnabledDescriptor)
        {
            update_state(true);
            refresh_containers();
        }
    }

    void ListViewBase::items_changed(Change const& change)
    {
        ++revision;
        auto action = change.CollectionChange();
        auto at = action == Action::Reset ? -1 : int32_t(change.Index());
        auto rebase = [&](int32_t& index)
        {
            if (index < 0) return;
            if (action == Action::Reset || ((action == Action::ItemChanged || action == Action::ItemRemoved) && index == at))
                index = -1;
            else if (action == Action::ItemInserted && at <= index) ++index;
            else if (action == Action::ItemRemoved && at < index) --index;
        };
        rebase(anchor);
        rebase(pendingIndexScroll);
        rebase(pressIndex);
        if (!reordering)
        {
            rebase(dragIndex);
            for (auto& index : dragIndices) rebase(index);
            if (IsDragSource() && (dragIndex < 0 || std::find(dragIndices.begin(), dragIndices.end(), -1) != dragIndices.end()))
                finish_drag(Operation::None);
        }
        Selector::items_changed(change);
        if (auto info = ItemsSource().try_as<Data::ISelectionInfo>()) read_selection(info);
    }

    void ListViewBase::refresh_items()
    {
        if (populating) { repeat = true; return; }
        if (panel.get())
        {
            populating = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ populating };
            do
            {
                repeat = false;
                populate();
            } while (repeat && panel.get());
        }
        InvalidateMeasure();
    }

    void ListViewBase::populate()
    {
        clear_slots();
        groupRows.clear();
        if (repeat || !panel.get()) return;
        auto target = panel.get();
        auto children = target.Children();
        auto view = ItemsSource().try_as<Data::ICollectionView>();
        auto groups = view ? view.CollectionGroups() : nullptr;
        if (groups)
        {
            int32_t groupIndex{}, first{};
            for (auto const& entry : groups)
            {
                auto group = entry.as<Data::ICollectionViewGroup>();
                choose_header(group, groupIndex++, first);
                if (repeat) return;
                first += int32_t(group.GroupItems().Size());
            }
        }
        // ItemLayout requests containers for its visible and cache ranges through
        // ItemContainerGenerator. Plain panels need all of their children now.
        bool virtualized = target.try_as<Controls::ItemsStackPanel>() || target.try_as<Controls::ItemsWrapGrid>() ||
            target.try_as<Controls::VirtualizingPanel>();
        if (virtualized) return;
        size_t group{};
        Visuals ordered;
        for (uint32_t i = 0; i <= Items().Size(); ++i)
        {
            while (group < groupRows.size() && groupRows[group].first == int32_t(i))
                ordered.push_back(groupRows[group++].header.get());
            if (i == Items().Size()) break;
            auto container = realize(i);
            if (repeat) return;
            ordered.push_back(container.as<Visual>());
        }
        children.ReplaceAll(ordered);
    }

    void ListViewBase::choose_header(Data::ICollectionViewGroup const& group, int32_t index, int32_t first)
    {
        auto value = group.Group();
        auto count = int32_t(group.GroupItems().Size());
        Controls::GroupStyle style{ nullptr };
        if (auto selector = GroupStyleSelector()) style = selector.SelectGroupStyle(value, 0);
        if (!style && GroupStyle().Size()) style = GroupStyle().GetAt(0);
        if (!count && style && style.HidesIfEmpty()) return;
        HeaderRow header{ nullptr };
        constexpr auto event = L"Microsoft.UI.Xaml.Controls.ListViewBase.ChoosingGroupHeaderContainer";
        if (has_handler(event))
        {
            auto args = make_self<ChoosingGroupHeaderContainerEventArgs>();
            args->index = index;
            args->group.set(value);
            using Args = Controls::ChoosingGroupHeaderContainerEventArgs;
            raise<ListHandler<Args>>(event, self().as<List>(), args.as<Args>());
            header = args->GroupHeaderContainer();
        }
        if (!header) header = new_header();
        get_self<ListViewBaseHeaderItem>(header)->groupIndex = index;
        if (style)
        {
            if (auto theme = style.HeaderContainerStyle()) header.Style(theme);
            header.ContentTemplate(style.HeaderTemplate());
            header.ContentTemplateSelector(style.HeaderTemplateSelector());
        }
        header.DataContext(value);
        header.Content(value);
        groupRows.push_back({ first, count, make_weak(header) });
        // The panel owns the header until the ordered children are published.
        panel.get().Children().Append(header);
    }

    ListViewBase::Container ListViewBase::realize(uint32_t index, bool prepare)
    {
        if (auto existing = ContainerFromIndex(int32_t(index))) return existing;
        constexpr auto event = L"Microsoft.UI.Xaml.Controls.ListViewBase.ChoosingItemContainer";
        auto item = Items().GetAt(index);
        if (!has_handler(event) || overridable().IsItemItsOwnContainerOverride(item))
            return ItemsControl::realize(index, prepare);
        auto before = revision;
        auto args = make_self<ChoosingItemContainerEventArgs>();
        args->index = int32_t(index);
        args->item.set(item);
        using Args = Controls::ChoosingItemContainerEventArgs;
        raise<ListHandler<Args>>(event, self().as<List>(), args.as<Args>());
        if (repeat || before != revision || index >= Items().Size() || !mux::runtime::same_item(item, Items().GetAt(index))) return nullptr;
        auto row = args->ItemContainer();
        if (!row) return ItemsControl::realize(index, prepare);
        if (IndexFromContainer(row) >= 0 || node(row).visual_parent()) throw hresult_invalid_argument();
        std::erase_if(recycled, [&](auto const& slot) { return slot->container.get() == row; });
        if (slots.size() <= index) slots.resize(index + 1);
        auto slot = std::make_unique<Slot>(tracking);
        slot->item.set(item);
        slot->container.set(row);
        slots[index] = std::move(slot);
        rowState.insert_or_assign(get_abi(row), RowState{ int32_t(index), args->IsContainerPrepared() });
        if (prepare) overridable().PrepareContainerForItemOverride(row, item);
        return row;
    }

    void ListViewBase::bind_row(Row const& row, int32_t index)
    {
        auto impl = get_self<Primitives::implementation::SelectorItem>(row);
        impl->attach(nullptr);
        row.IsSelected(selected(index));
        impl->attach(self().as<Primitives::Selector>());
        impl->update_state(false);
    }

    void ListViewBase::PrepareContainerForItemOverride(Container const& container, Object const& item)
    {
        auto row = container.try_as<Row>();
        auto index = IndexFromContainer(container);
        if (!row || index < 0) { Selector::PrepareContainerForItemOverride(container, item); return; }
        for (auto const& group : groupRows)
            if (index >= group.first && index - group.first < group.count)
            {
                slots[index]->header = group.header.get();
                break;
            }
        auto& state = rowState.try_emplace(get_abi(row), RowState{ index }).first->second;
        bool alreadyPrepared = std::exchange(state.prepared, false);
        bool defer = !alreadyPrepared && container != item && defer_content();
        if (!alreadyPrepared && !defer && !has_handler(L"Microsoft.UI.Xaml.Controls.ListViewBase.ContainerContentChanging"))
            Selector::PrepareContainerForItemOverride(container, item);
        else
        {
            if (!alreadyPrepared && container != item)
            {
                auto style = ItemContainerStyle();
                if (!style) if (auto selector = ItemContainerStyleSelector()) style = selector.SelectStyle(item, row);
                if (style) row.Style(style);
                row.ContentTemplate(ItemTemplate());
                row.ContentTemplateSelector(ItemTemplateSelector());
            }
            bind_row(row, index);
            if (!alreadyPrepared && container != item && (row.ContentTemplate() || row.Template()))
                row.ApplyTemplate();
            if (IndexFromContainer(row) != index) return;
            auto handled = content_changing(row, item, index, false, defer);
            if (!handled && !alreadyPrepared && container != item && IndexFromContainer(row) == index)
            {
                row.DataContext(item);
                row.Content(mux::runtime::item_value(item, DisplayMemberPath()));
            }
        }
    }

    void ListViewBase::ClearContainerForItemOverride(Container const& container, Object const& item)
    {
        if (auto row = container.try_as<Row>())
        {
            std::erase_if(phases, [&](auto const& phase) { return phase->args.get().ItemContainer() == row; });
            auto old = rowState.extract(get_abi(row));
            if (!old.empty() && old.mapped().placeholder) placeholder(row, false);
            content_changing(row, item, old.empty() ? -1 : old.mapped().index, true);
        }
        Selector::ClearContainerForItemOverride(container, item);
    }

    ListViewBase::Size ListViewBase::MeasureOverride(Size const& size)
    {
        measureStart = std::chrono::steady_clock::now();
        return Selector::MeasureOverride(size);
    }

    bool ListViewBase::defer_content()
    {
        if (!measuring || !ShowsScrollingPlaceholders() || viewChanging || !DispatcherQueue() ||
            std::chrono::steady_clock::now() - measureStart < budget) return false;
        auto scroll = viewer.get();
        if (!scroll) return false;
        // A fresh layout has no sample for estimating the placeholder size.
        if (auto stack = ItemsPanelRoot().try_as<Controls::ItemsStackPanel>())
            return stack.ScrollingDirection() != PanelScrollingDirection::None;
        if (auto wrap = ItemsPanelRoot().try_as<Controls::ItemsWrapGrid>())
            return wrap.ScrollingDirection() != PanelScrollingDirection::None;
        return false;
    }

    void ListViewBase::placeholder(Row const& row, bool visible)
    {
        auto impl = get_self<Primitives::implementation::SelectorItem>(row);
        if (!visible)
        {
            impl->update(MinWidthDescriptor, Source::Inherited, std::nullopt);
            impl->update(MinHeightDescriptor, Source::Inherited, std::nullopt);
            impl->update(BackgroundDescriptor, Source::Inherited, std::nullopt);
            return;
        }
        auto old = row.RenderSize();
        if (old.Width <= 0 || old.Height <= 0)
            if (auto sample = ContainerFromIndex(visibleStart).try_as<Visual>()) old = sample.RenderSize();
        if (old.Width > 0) impl->update(MinWidthDescriptor, Source::Inherited, box_value(double(old.Width)));
        if (old.Height > 0) impl->update(MinHeightDescriptor, Source::Inherited, box_value(double(old.Height)));
        auto color = resource(L"ListViewItemPlaceholderBackground");
        Media::Brush brush = color ? color->try_as<Media::Brush>() : nullptr;
        if (!brush) brush = Media::SolidColorBrush({ 32, 128, 128, 128 });
        impl->update(BackgroundDescriptor, Source::Inherited, brush);
    }

    bool ListViewBase::content_changing(Row const& row, Object const& item, int32_t index, bool recycling, bool defer)
    {
        constexpr auto event = L"Microsoft.UI.Xaml.Controls.ListViewBase.ContainerContentChanging";
        if (!defer && !has_handler(event)) return false;
        auto args = make_self<ContentImpl>();
        args->item.set(item);
        args->index = index;
        args->recycling = recycling;
        args->container = row;
        auto value = args.as<ContentArgs>();
        if (has_handler(event)) raise<ListHandler<ContentArgs>>(event, self().as<List>(), value);
        if (!recycling && IndexFromContainer(row) != index) return true;
        if (defer && !args->Handled())
        {
            rowState.at(get_abi(row)).placeholder = true;
            placeholder(row, true);
            args->setContent = true;
        }
        if (args->callback.get() || args->setContent) enqueue_phase(value);
        return defer || args->Handled();
    }

    void ListViewBase::enqueue_phase(ContentArgs const& args)
    {
        auto next = std::make_unique<Phase>(tracking);
        next->args.set(args);
        phases.push_back(std::move(next));
        if (phaseScheduled) return;
        phaseScheduled = true;
        auto queue = DispatcherQueue();
        if (queue && queue.TryEnqueue([weak = get_weak()] { if (auto owner = weak.get()) owner->run_phases(); })) return;
        run_phases();
    }

    void ListViewBase::run_phases()
    {
        auto start = std::chrono::steady_clock::now();
        while (!phases.empty())
        {
            auto next = std::min_element(phases.begin(), phases.end(), [](auto const& a, auto const& b)
            {
                return a->args.get().Phase() < b->args.get().Phase();
            });
            auto args = (*next)->args.get();
            phases.erase(next);
            auto impl = get_self<ContentImpl>(args);
            auto row = args.ItemContainer();
            if (!row || IndexFromContainer(row) != (args.InRecycleQueue() ? -1 : args.ItemIndex())) continue;
            if (std::exchange(impl->setContent, false))
            {
                auto state = rowState.find(get_abi(row));
                if (state == rowState.end() || !std::exchange(state->second.placeholder, false)) continue;
                placeholder(row, false);
                row.DataContext(args.Item());
                row.Content(mux::runtime::item_value(args.Item(), DisplayMemberPath()));
                if (IndexFromContainer(row) != args.ItemIndex()) continue;
            }
            auto callback = impl->callback.get();
            impl->callback.set(nullptr);
            args.Handled(false);
            if (callback) callback(self().as<List>(), args);
            if (impl->callback.get()) enqueue_phase(args);
            if (!phases.empty() && std::chrono::steady_clock::now() - start >= budget)
            {
                auto queue = DispatcherQueue();
                if (queue && queue.TryEnqueue([weak = get_weak()] { if (auto owner = weak.get()) owner->run_phases(); })) return;
            }
        }
        phaseScheduled = false;
    }

    ListViewBase::Mode ListViewBase::DefaultSelectionMode() { return Mode::Single; }

    bool ListViewBase::DefaultIsSwipeEnabled() { return true; }

    bool ListViewBase::DefaultIsZoomedInView() { return true; }

    bool ListViewBase::DefaultIsMultiSelectCheckBoxEnabled() { return true; }

    bool ListViewBase::DefaultShowsScrollingPlaceholders() { return true; }

    double ListViewBase::DefaultDataFetchSize() { return 3; }

    Controls::IncrementalLoadingTrigger ListViewBase::DefaultIncrementalLoadingTrigger() { return Controls::IncrementalLoadingTrigger::Edge; }

    ListViewBase::Vector ListViewBase::SelectedItems() { return selected_items().as<Vector>(); }

    void ListViewBase::SelectRange(Range const& range) { change_range(range, true, false); }

    void ListViewBase::DeselectRange(Range const& range) { change_range(range, false, false); }

    bool ListViewBase::highlighted(int32_t, bool chosen) { return chosen && SelectionMode() != Mode::None; }

    ListViewBase::HeaderRow ListViewBase::new_header() { return Controls::ListViewHeaderItem{}; }

    Controls::Panel ListViewBase::new_panel() { return Controls::ItemsStackPanel{}; }

    void ListViewBase::SetDesiredContainerUpdateDuration(Time const& duration) { budget = duration; }

    void ListViewBase::ScrollIntoView(Object const& item) { ScrollIntoView(item, Alignment::Default); }

    bool ListViewBase::IsDragSource() { return !!dragItems.get(); }

    Controls::ScrollViewer ListViewBase::scroll_host() { return viewer.get(); }

    Controls::ItemsPresenter ListViewBase::items_presenter() { return presenter.get(); }
}
#endif
