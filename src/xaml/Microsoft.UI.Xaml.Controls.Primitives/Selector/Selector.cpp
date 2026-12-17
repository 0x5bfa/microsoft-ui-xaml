// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_SELECTORPEERS)
    Selector::Peer Selector::OnCreateAutomationPeer()
    {
        return Automation::Peers::SelectorAutomationPeer(self().as<Primitives::Selector>());
    }

    void Selector::notify_automation(Controls::SelectionChangedEventArgs const& args)
    {
        using namespace Automation::Peers;
        using Event = AutomationEvents;
        if (!AutomationPeer::ListenerExists(Event::SelectionPatternOnInvalidated) &&
            !AutomationPeer::ListenerExists(Event::SelectionItemPatternOnElementSelected) &&
            !AutomationPeer::ListenerExists(Event::SelectionItemPatternOnElementAddedToSelection) &&
            !AutomationPeer::ListenerExists(Event::SelectionItemPatternOnElementRemovedFromSelection)) return;
        auto current = FrameworkElementAutomationPeer::CreatePeerForElement(self()).try_as<SelectorAutomationPeer>();
        if (current) get_self<Automation::Peers::implementation::SelectorAutomationPeer>(current)->selection_events(args);
    }
#elif defined(WINUI_XAML_FROM_SELECTORINPUT)
    void Selector::PrepareContainerForItemOverride(Container const& container, Object const& item)
    {
        ItemsControl::PrepareContainerForItemOverride(container, item);
        if (auto row = container.try_as<Primitives::SelectorItem>())
        {
            auto target = get_self<SelectorItem>(row);
            target->attach(nullptr);
            auto index = IndexFromContainer(container);
            if (index >= 0 && row.IsSelected() != selected(index)) row.IsSelected(selected(index));
            target->attach(self().as<Primitives::Selector>());
            target->update_state(false);
        }
    }

    void Selector::ClearContainerForItemOverride(Container const& container, Object const& item)
    {
        if (auto row = container.try_as<Primitives::SelectorItem>()) get_self<SelectorItem>(row)->attach(nullptr);
        ItemsControl::ClearContainerForItemOverride(container, item);
    }

    bool Selector::GetIsSelectionActive(Xaml::DependencyObject const& element)
    {
        if (!element) throw hresult_invalid_argument();
        auto value = element.try_as<Primitives::Selector>();
        return value && get_self<Selector>(value)->active;
    }

    void Selector::refresh_containers()
    {
        for (auto const& slot : slots)
            if (slot)
                if (auto row = slot->container.get().try_as<Primitives::SelectorItem>())
                    get_self<SelectorItem>(row)->update_state(true);
    }

    void Selector::selection_active(bool value)
    {
        if (std::exchange(active, value) == value) return;
        update_state(true);
        refresh_containers();
    }

    void Selector::OnGotFocus(Xaml::RoutedEventArgs const& e)
    {
        auto index = IndexFromContainer(e.OriginalSource().try_as<Container>());
        if (index >= 0) focusedIndex = index;
        selection_active(true);
    }

    void Selector::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        if (auto surface = host())
            for (auto current = surface->focused.get(); current; current = node(current).visual_parent())
                if (current == self()) return;
        selection_active(false);
    }

    void Selector::activate(int32_t index, bool)
    {
        if (index >= 0 && selectable(index)) select_only(index);
    }

    bool Selector::selectable(int32_t index)
    {
        if (index < 0 || uint32_t(index) >= Items().Size()) return false;
        auto item = ContainerFromIndex(index).try_as<Controls::Control>();
        if (!item) item = Items().GetAt(index).try_as<Primitives::SelectorItem>();
        return !item || (item.IsEnabled() && item.Visibility() == Xaml::Visibility::Visible);
    }

    void Selector::selection_changed(int32_t, int32_t current)
    {
        if (current < 0) return;
        focusedIndex = current;
        scroll_to(current);
    }

    void Selector::focus_item(int32_t index, Xaml::FocusState state)
    {
        if (!selectable(index)) return;
        focusedIndex = index;
        scroll_to(index);
        if (auto target = ContainerFromIndex(index).try_as<Visual>()) target.Focus(state);
    }

    void Selector::scroll_to(int32_t index)
    {
        auto row = ContainerFromIndex(index).try_as<Visual>();
        if (!row) return;
        for (auto parent = node(row).visual_parent(); parent; parent = node(parent).visual_parent())
        {
            auto viewer = parent.try_as<Controls::ScrollViewer>();
            if (!viewer) continue;
            auto bounds = node(row).absolute();
            auto viewport = node(viewer).absolute();
            auto offset = [](double start, double size, double extent)
            {
                if (start < 0 || size > extent) return start;
                return std::max(0., start + size - extent);
            };
            auto x = offset(bounds.X - viewport.X, bounds.Width, viewer.ViewportWidth());
            auto y = offset(bounds.Y - viewport.Y, bounds.Height, viewer.ViewportHeight());
            if (x || y) viewer.ChangeView(viewer.HorizontalOffset() + x, viewer.VerticalOffset() + y, nullptr, true);
            break;
        }
    }

    int32_t Selector::navigate(Key key, int32_t current)
    {
        auto count = int32_t(Items().Size());
        if (!count) return -1;
        int32_t step = 1, target = current;
        switch (key)
        {
        case Key::Home: target = 0; break;
        case Key::End: target = count - 1; step = -1; break;
        case Key::GamepadLeftTrigger: case Key::GamepadLeftShoulder: case Key::PageUp:
        case Key::GamepadRightTrigger: case Key::GamepadRightShoulder: case Key::PageDown:
        {
            bool back = key == Key::PageUp || key == Key::GamepadLeftTrigger || key == Key::GamepadLeftShoulder;
            auto row = ContainerFromIndex(std::max(current, 0)).try_as<Visual>();
            float height = row ? row.RenderSize().Height : 0;
            float page = RenderSize().Height;
            if (row)
                for (auto ancestor = node(row).visual_parent(); ancestor; ancestor = node(ancestor).visual_parent())
                    if (auto viewer = ancestor.try_as<Controls::ScrollViewer>())
                    {
                        page = float(viewer.ViewportHeight());
                        break;
                    }
            step = back ? -1 : 1;
            target = std::clamp(current + step * (height > 0 ? std::max(1, int32_t(page / height) - 1) : 1), 0, count - 1);
            break;
        }
        case Key::Left: case Key::Right: case Key::Up: case Key::Down:
            if (key == Key::Up || (key != Key::Down && (key == Key::Left) !=
                (FlowDirection() == Xaml::FlowDirection::RightToLeft))) step = -1;
            target = current < 0 ? (step > 0 ? 0 : count - 1) : current + step;
            break;
        default: return -1;
        }
        while (target >= 0 && target < count)
        {
            if (selectable(target)) return target;
            target += step;
        }
        return -1;
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Selector/Selector.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/SelectorItem/SelectorItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/Selector/SelectionChangedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using mux::runtime::same_item;
    using Collection = Controls::implementation::ItemCollection;

    namespace
    {
        struct Guard
        {
            explicit Guard(bool& value) : flag(value), previous(std::exchange(flag, true)) {}
            ~Guard() { flag = previous; }
            bool& flag;
            bool previous;
        };

        auto event_items(Selector::Values const& values)
        {
            auto list = make<mux::runtime::ObjectVector<mux::runtime::Object>>();
            list.ReplaceAll(values);
            return list;
        }
    }

    Selector::~Selector()
    {
        try { if (currentToken) monitored.get().CurrentChanged(currentToken); }
        catch (...) { /* A collection view can disconnect before its selector. */ }
    }

    int32_t Selector::index_of(Object const& item)
    {
        auto items = Items();
        uint32_t index{};
        if (items.IndexOf(item, index)) return int32_t(index);
        for (uint32_t i = 0; i < items.Size(); ++i)
            if (same_item(items.GetAt(i), item)) return int32_t(i);
        return -1;
    }

    int32_t Selector::find_value(Object const& value)
    {
        auto path = SelectedValuePath();
        if (path.empty()) return index_of(value);
        auto items = Items();
        for (uint32_t i = 0; i < items.Size(); ++i)
            if (same_item(mux::runtime::item_value(items.GetAt(i), path), value)) return int32_t(i);
        return -1;
    }

    bool Selector::selected(int32_t index) const
    {
        return index >= 0 && std::find(indices.begin(), indices.end(), index) != indices.end();
    }

    void Selector::select_only(int32_t index)
    {
        if (index < 0) apply_selection({});
        else if (uint32_t(index) < Items().Size()) apply_selection({ index });
    }

    void Selector::set_selected(int32_t index, bool value)
    {
        if (changing || index < 0 || uint32_t(index) >= Items().Size() || selected(index) == value) return;
        auto next = indices;
        if (!value) std::erase(next, index);
        else if (multiple()) next.push_back(index);
        else next = { index };
        apply_selection(std::move(next));
    }

    void Selector::mark(int32_t index, Object const& item, bool value)
    {
        if (index < 0) return;
        auto row = ContainerFromIndex(index).try_as<Primitives::SelectorItem>();
        if (!row || ItemFromContainer(row) != item) row = item.try_as<Primitives::SelectorItem>();
        if (row && row.IsSelected() != value) row.IsSelected(value);
    }

    void Selector::apply_selection(Indices next, Object const& custom, bool preserveValue)
    {
        if (changing) return;
        Values added, removed, values;
        {
            Guard guard(changing);
            auto items = Items();
            if (custom) next = { -1 };
            for (auto index : next) values.push_back(index < 0 ? custom : items.GetAt(index));

            auto previous = indices.empty() ? -1 : indices.front();
            auto oldItem = selection.empty() ? Object{ nullptr } : selection.front()->get();
            auto current = next.empty() ? -1 : next.front();
            auto item = values.empty() ? Object{ nullptr } : values.front();
            // A view may veto a currency change. Restore the initiating DP in that case.
            if (synchronized() && !same_item(monitored.get().CurrentItem(), item))
            {
                auto view = monitored.get();
                view.MoveCurrentTo(item);
                if (!same_item(view.CurrentItem(), item) && previous >= -1 &&
                    (previous < 0 || (uint32_t(previous) < items.Size() && items.GetAt(previous) == oldItem)))
                {
                    next = indices;
                    values.clear();
                    for (auto const& entry : selection) values.push_back(entry->get());
                    current = previous;
                    item = oldItem;
                    preserveValue = false;
                }
            }

            // Compare by occurrence, not just value. Two identical items may both be selected.
            std::map<int32_t, size_t> positions;
            for (size_t i = 0; i < next.size(); ++i) positions.emplace(next[i], i);
            std::vector<bool> kept(next.size());
            for (size_t i = 0; i < indices.size(); ++i)
            {
                auto value = selection[i]->get();
                auto found = positions.find(indices[i]);
                if (found != positions.end() && same_item(value, values[found->second])) kept[found->second] = true;
                else
                {
                    mark(indices[i], value, false);
                    removed.push_back(value);
                }
            }
            decltype(selection) pending;
            for (size_t i = 0; i < values.size(); ++i)
            {
                if (!kept[i])
                {
                    mark(next[i], values[i], true);
                    added.push_back(values[i]);
                }
                auto entry = std::make_unique<mux::runtime::tracker_ref<Object>>(tracking);
                entry->set(values[i]);
                pending.push_back(std::move(entry));
            }
            selection.swap(pending);
            indices = std::move(next);
            if (current != SelectedIndex()) SelectedIndex(current);
            if (!same_item(SelectedItem(), item)) SelectedItem(item);
            if (!preserveValue)
            {
                auto value = item ? mux::runtime::item_value(item, SelectedValuePath()) : nullptr;
                if (!same_item(SelectedValue(), value)) SelectedValue(value);
            }
            if (previous != current || !same_item(oldItem, item)) selection_changed(previous, current);
            write_selection(values);
        }

        // Handlers may start another transaction. The two delta vectors must stay independent.
        if (!added.empty() || !removed.empty())
        {
            auto args = make_self<Controls::implementation::SelectionChangedEventArgs>(
                event_items(removed), event_items(added));
            args->original.set(self());
            auto event = args.as<Controls::SelectionChangedEventArgs>();
            raise<Controls::SelectionChangedEventHandler>(
                L"Microsoft.UI.Xaml.Controls.Primitives.Selector.SelectionChanged", self(), event);
            notify_automation(event);
        }
        if (std::exchange(refreshSelection, false)) reconcile(Action::Reset, 0);
    }

    Controls::ItemCollection Selector::selected_items()
    {
        if (!publicSelection.get())
        {
            auto list = make_self<Collection>();
            Values values;
            for (auto const& entry : selection) values.push_back(entry->get());
            list->ReplaceAll(values);
            list->validate = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get(); owner && !owner->writingList && !owner->multiple())
                    throw hresult_illegal_method_call(L"SelectedItems requires multiple selection.");
            };
            list->changed = [weak = get_weak()](auto const&, auto const& next)
            {
                if (auto owner = weak.get(); owner && !owner->writingList) owner->edit_selection(next);
            };
            publicSelection.set(list.as<Controls::ItemCollection>());
        }
        return publicSelection.get();
    }

    void Selector::edit_selection(Values const& values)
    {
        auto items = Items();
        Indices next;
        std::set<int32_t> used;
        for (auto const& value : values)
        {
            for (int32_t i = 0; i < int32_t(items.Size()); ++i)
                if (!used.contains(i) && same_item(items.GetAt(i), value))
                {
                    used.insert(i);
                    next.push_back(i);
                    break;
                }
        }
        apply_selection(std::move(next));
    }

    void Selector::write_selection(Values const& values)
    {
        auto list = publicSelection.get();
        if (!list || get_self<Collection>(list)->snapshot() == values) return;
        Guard guard(writingList);
        list.Clear();
        for (auto const& value : values) list.Append(value);
    }

    void Selector::watch_view()
    {
        auto next = ItemsSource().try_as<Data::ICollectionView>();
        if (monitored.get() == next) return;
        if (currentToken) monitored.get().CurrentChanged(std::exchange(currentToken, event_token{}));
        monitored.set(next);
        if (next)
            currentToken = next.CurrentChanged([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->follow_current();
            });
    }

    bool Selector::synchronized()
    {
        return monitored.get() && !multiple() && !IsSynchronizedWithCurrentItem();
    }

    void Selector::follow_current()
    {
        if (!changing && synchronized())
        {
            auto index = monitored.get().CurrentPosition();
            select_only(index >= 0 && uint32_t(index) < Items().Size() ? index : -1);
        }
    }

    void Selector::synchronize_current()
    {
        if (synchronized()) follow_current();
        else select_only(-1);
    }

    void Selector::replacing(Property const& key, Object const& old, Object const& next)
    {
        ItemsControl::replacing(key, old, next);
        if (changing) return;
        if (&key == &SelectedIndexDescriptor)
        {
            auto index = unbox_value<int32_t>(next);
            auto count = int32_t(Items().Size());
            if (count && (index < -1 || index >= count)) throw hresult_invalid_argument();
        }
        if (&key == &IsSynchronizedWithCurrentItemDescriptor && next && unbox_value<bool>(next))
            throw hresult_invalid_argument();
    }

    void Selector::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &ItemsSourceDescriptor)
        {
            Guard guard(replacingSource);
            ItemsControl::replaced(key, old, next);
            return;
        }
        ItemsControl::replaced(key, old, next);
        if (changing) return;
        if (&key == &SelectedIndexDescriptor)
        {
            auto index = SelectedIndex();
            pendingItem.set(nullptr);
            if (index < -1 || index >= int32_t(Items().Size()))
            {
                pendingIndex = index;
                Guard guard(changing);
                SelectedIndex(unbox_value<int32_t>(old));
            }
            else
            {
                pendingIndex = -1;
                select_only(index);
            }
        }
        else if (&key == &SelectedItemDescriptor)
        {
            int32_t index = next ? index_of(next) : -1;
            if (next && index < 0 && !allow_custom())
            {
                if (!ItemsSource()) pendingItem.set(next);
                Guard guard(changing);
                SelectedItem(old);
                return;
            }
            pendingItem.set(nullptr);
            pendingIndex = -1;
            if (next && index < 0) apply_selection({}, next);
            else select_only(index);
        }
        else if (&key == &SelectedValueDescriptor || &key == &SelectedValuePathDescriptor)
        {
            auto index = find_value(SelectedValue());
            apply_selection(index < 0 ? Indices{} : Indices{ index }, nullptr,
                &key == &SelectedValuePathDescriptor || !Items().Size());
        }
        else if (&key == &IsSynchronizedWithCurrentItemDescriptor) synchronize_current();
    }

    void Selector::items_changed(Change const& change)
    {
        if (changing) refreshSelection = true;
        else reconcile(change.CollectionChange(), int32_t(change.Index()));
        ItemsControl::items_changed(change);
    }

    void Selector::reconcile(Action action, int32_t at)
    {
        watch_view();
        auto items = Items();
        auto count = int32_t(items.Size());
        Indices next;
        auto rebase = [&](int32_t i)
        {
            if (action == Action::ItemInserted && i >= at) return i + 1;
            if (action == Action::ItemRemoved && i > at) return i - 1;
            if ((action == Action::ItemChanged || action == Action::ItemRemoved) && i == at) return -2;
            return i;
        };
        focusedIndex = action == Action::Reset ? -1 : rebase(focusedIndex);
        if (focusedIndex == -2) focusedIndex = std::min(at, count - 1);
        for (size_t i = 0; i < indices.size(); ++i)
        {
            auto& index = indices[i];
            index = rebase(index);
            if (index >= 0 && index < count && !replacingSource &&
                same_item(items.GetAt(index), selection[i]->get())) next.push_back(index);
        }
        if (action == Action::Reset && synchronized())
        {
            auto index = monitored.get().CurrentPosition();
            next.clear();
            if (index >= 0 && index < count) next.push_back(index);
        }
        if (action != Action::ItemRemoved && !ItemTemplate())
        {
            auto begin = action == Action::Reset ? 0 : at;
            auto end = action == Action::Reset ? count : std::min(count, at + 1);
            for (int32_t i = begin; i < end; ++i)
            {
                auto row = items.GetAt(i).try_as<Primitives::SelectorItem>();
                if (row && row.IsSelected() && std::find(next.begin(), next.end(), i) == next.end())
                {
                    if (!multiple()) next.clear();
                    next.push_back(i);
                }
            }
        }
        if (pendingIndex >= 0 && pendingIndex < count)
            next = { std::exchange(pendingIndex, -1) };
        if (auto pending = pendingItem.get())
        {
            auto index = index_of(pending);
            if (index >= 0) next = { index };
            if (index >= 0 || ItemsSource()) pendingItem.set(nullptr);
        }
        // Inserting or removing a list item does not remove an editable ComboBox's
        // custom value. That selection has no item index to rebase.
        if (next.empty() && action != Action::Reset && allow_custom() &&
            indices.size() == 1 && indices.front() == -1)
        {
            apply_selection({}, selection.front()->get());
            return;
        }
        if (next.empty() && selection.empty() && SelectedValue())
        {
            auto index = find_value(SelectedValue());
            if (index >= 0) next.push_back(index);
            else if (!ItemsSource() || !count) return;
        }
        apply_selection(std::move(next));
    }

    int32_t Selector::DefaultSelectedIndex() { return -1; }

    bool Selector::multiple() { return false; }

    bool Selector::highlighted(int32_t, bool isSelected) { return isSelected; }

    Selector::Indices const& Selector::selected_indices() const { return indices; }

    bool Selector::allow_custom() { return false; }
}
#endif
