// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ItemClickEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewItem/ListViewItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/GridViewItem/GridViewItem.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;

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

    // Handle navigation before the scrolling host sees a key bubbled from an item.
    void ListViewItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (auto view = selector.get().try_as<Controls::ListViewBase>())
            get_self<ListViewBase>(view)->OnKeyDown(args);
    }

    void GridViewItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (auto view = selector.get().try_as<Controls::ListViewBase>())
            get_self<ListViewBase>(view)->OnKeyDown(args);
    }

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
}
