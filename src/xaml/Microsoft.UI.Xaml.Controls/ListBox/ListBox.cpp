// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListBox/ListBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListBox/ListBoxItem.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using mux::runtime::Key;
    using Mode = Controls::SelectionMode;

    ListBox::Peer ListBox::OnCreateAutomationPeer()
    {
        return Automation::Peers::ListBoxAutomationPeer(self().as<Controls::ListBox>());
    }

    ListBox::Visual ListBox::default_content()
    {
        Controls::ScrollViewer viewer;
        viewer.IsTabStop(false);
        viewer.HorizontalScrollMode(Controls::ScrollMode::Disabled);
        viewer.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Auto);
        viewer.Content(ItemsControl::default_content());
        return viewer;
    }

    void ListBox::replaced(Property const& key, Object const& old, Object const& value)
    {
        Selector::replaced(key, old, value);
        if (&key == &SelectionModeDescriptor)
        {
            anchor = -1;
            if (!multiple() && SelectedIndex() >= 0) select_only(SelectedIndex());
            synchronize_current();
        }
        if (&key == &IsEnabledDescriptor) update_state(true);
    }

    void ListBox::update_state(bool transitions)
    {
        if (!Template()) return;
        auto control = self().as<Controls::Control>();
        Xaml::VisualStateManager::GoToState(control, IsEnabled() ? L"Normal" : L"Disabled", transitions);
        Xaml::VisualStateManager::GoToState(control, active ? L"Focused" : L"Unfocused", transitions);
    }

    void ListBox::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        Selector::OnGotFocus(args);
        if (args.OriginalSource() == self() && FocusState() != Xaml::FocusState::Unfocused)
            focus_item(focusedIndex < 0 ? navigate(Key::Home, -1) : focusedIndex, FocusState());
    }

    void ListBox::selection_changed(int32_t previous, int32_t current)
    {
        if (current >= 0 && (previous < 0 || !multiple()))
        {
            Selector::selection_changed(previous, current);
            if (!ContainerFromIndex(current)) pendingScroll = current;
        }
    }

    void ListBox::items_changed(Change const& change)
    {
        auto rebase = [&](int32_t& index)
        {
            int32_t at = int32_t(change.Index());
            switch (change.CollectionChange())
            {
            case Action::Reset: index = -1; break;
            case Action::ItemInserted: if (at <= index) ++index; break;
            case Action::ItemRemoved:
                if (at < index) --index;
                else if (at == index) index = -1;
                break;
            case Action::ItemChanged: if (at == index) index = -1; break;
            }
        };
        rebase(anchor);
        rebase(pendingScroll);
        Selector::items_changed(change);
    }

    void ListBox::ScrollIntoView(Object const& item)
    {
        auto index = index_of(item);
        if (index < 0) return;
        auto target = ContainerFromIndex(index).try_as<Visual>();
        if (target && target.RenderSize().Height > 0)
        {
            pendingScroll = -1;
            scroll_to(index);
        }
        else
        {
            pendingScroll = index;
            InvalidateArrange();
        }
    }

    ListBox::Size ListBox::ArrangeOverride(Size const& size)
    {
        auto result = Selector::ArrangeOverride(size);
        if (pendingScroll >= 0) scroll_to(std::exchange(pendingScroll, -1));
        return result;
    }

    void ListBox::select_range(int32_t from, int32_t to, bool keep)
    {
        if (from > to) std::swap(from, to);
        Indices next;
        std::set<int32_t> retained;
        // The first selected item stays primary when an extended range overlaps it.
        for (auto index : selected_indices())
            if (keep || (index >= from && index <= to))
            {
                next.push_back(index);
                retained.insert(index);
            }
        for (int32_t i = from; i <= to; ++i)
            if (!retained.contains(i)) next.push_back(i);
        apply_selection(std::move(next));
    }

    void ListBox::SelectAll()
    {
        if (!multiple()) throw hresult_error(HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED));
        if (auto count = Items().Size()) select_range(0, int32_t(count - 1), true);
    }

    void ListBox::activate(int32_t index, bool pointer)
    {
        if (!selectable(index)) return;
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
        if (pointer) focus_item(index, Xaml::FocusState::Pointer);
        auto mode = SelectionMode();
        bool control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        if (mode == Mode::Extended && shift)
        {
            if (!control || pointer) select_range(std::max(0, anchor), index, control);
            return;
        }
        if (mode == Mode::Extended) anchor = index;
        if (mode == Mode::Multiple || control) set_selected(index, !selected(index));
        else select_only(index);
    }

    void ListBox::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        auto key = args.Key();
        bool control = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (key == Key::Space || key == Key::Enter || key == Key::GamepadA)
        {
            if (GetKeyState(VK_MENU) & 0x8000) return;
            auto index = IndexFromContainer(args.OriginalSource().try_as<Container>());
            if (index < 0) return;
            activate(index, false);
        }
        else if (key == Key::A && control && multiple() && Items().Size())
        {
            if (selected_indices().size() == Items().Size()) select_only(-1);
            else SelectAll();
        }
        else
        {
            auto index = navigate(key, focusedIndex);
            if (index < 0 || index == focusedIndex) return;
            auto mode = SelectionMode();
            if (mode == Mode::Extended && (GetKeyState(VK_SHIFT) & 0x8000))
                select_range(std::max(0, anchor), index, control);
            else if (!control && (mode == Mode::Extended || (mode == Mode::Single && SingleSelectionFollowsFocus())))
            {
                if (mode == Mode::Extended) anchor = index;
                select_only(index);
            }
            focus_item(index, Xaml::FocusState::Keyboard);
        }
        args.Handled(true);
    }

    bool ListBox::DefaultSingleSelectionFollowsFocus() { return true; }

    ListBox::Vector ListBox::SelectedItems() { return selected_items().as<Vector>(); }

    bool ListBox::multiple() { return SelectionMode() != Controls::SelectionMode::Single; }

    bool ListBox::IsItemItsOwnContainerOverride(Object const& item) { return !!item.try_as<Controls::ListBoxItem>(); }

    ListBox::Container ListBox::GetContainerForItemOverride() { return Controls::ListBoxItem{}; }
}
