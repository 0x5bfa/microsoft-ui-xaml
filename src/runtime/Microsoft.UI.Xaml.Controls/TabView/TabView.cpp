// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TabView/TabView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TabViewItem/TabViewItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/TabViewListView/TabViewListView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TabView/TabViewTabCloseRequestedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TabView/TabViewTabDragStartingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TabView/TabViewTabDragCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TabView/TabViewTabDroppedOutsideEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SelectionChangedEventArgs/SelectionChangedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using PrimitiveStrip = Primitives::TabViewListView;
        using StripImpl = Primitives::implementation::TabViewListView;
        using Action = winrt::Windows::Foundation::Collections::CollectionChange;
        using Key = mux::runtime::Key;
        using Modifiers = winrt::Windows::System::VirtualKeyModifiers;
        struct Updating
        {
            bool& flag;
            bool previous;
            explicit Updating(bool& value) : flag(value), previous(std::exchange(value, true)) {}
            ~Updating() { flag = previous; }
        };

        bool inside(Xaml::UIElement const& root)
        {
            if (!root || !root.XamlRoot()) return false;
            auto focused = Input::FocusManager::GetFocusedElement(root.XamlRoot()).try_as<Xaml::UIElement>();
            for (; focused; focused = Xaml::implementation::UIElement::node(focused).visual_parent())
                if (focused == root) return true;
            return false;
        }
    }

    TabView::TabView()
    {
        initialize(TabItemsDescriptor, make_self<ItemCollection>().as<Vector>());
        initialize(IsTabStopDescriptor, box_value(false));
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->watch_window(view->CanTearOutTabs());
        });
        Unloaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->watch_window(false);
        });
    }

    TabView::~TabView()
    {
        disconnect();
        try { detach_window(); }
        catch (hresult_error const&) { /* The app window may already have closed. */ }
    }

    TabView::Peer TabView::OnCreateAutomationPeer()
    {
        return Automation::Peers::TabViewAutomationPeer(self().as<View>());
    }

    TabView::Container TabView::ContainerFromIndex(int32_t index)
    {
        auto view = strip.get();
        return view ? view.ContainerFromIndex(index) : nullptr;
    }

    TabView::Container TabView::ContainerFromItem(Object const& item)
    {
        auto view = strip.get();
        return view ? view.ContainerFromItem(item) : nullptr;
    }

    TabView::Tab TabView::tab_at(int32_t index)
    {
        return ContainerFromIndex(index).try_as<Tab>();
    }

    TabView::Tab TabView::tab_for(Object const& item)
    {
        if (auto tab = item.try_as<Tab>()) return tab;
        return ContainerFromItem(item).try_as<Tab>();
    }

    TabView::Tab TabView::selected_tab()
    {
        auto selected = SelectedItem();
        if (auto tab = tab_at(SelectedIndex())) return tab;
        return tab_for(selected);
    }

    void TabView::disconnect()
    {
        for (auto& revoke : detach) revoke();
        detach.clear();
        if (auto previous = strip.get())
        {
            if (auto old = previous.try_as<PrimitiveStrip>()) get_self<StripImpl>(old)->view = nullptr;
            node(previous).update(MaxWidthDescriptor, Source::Template, std::nullopt);
            if (dragOver) node(previous).update(MinWidthDescriptor, Source::Coercion, std::nullopt);
        }
        dragOver = false;
        strip = nullptr;
        scroller = nullptr;
        increase = nullptr;
        decrease = nullptr;
    }

    void TabView::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnApplyTemplate");
        Control::OnApplyTemplate();
        disconnect();
        auto view = GetTemplateChild(L"TabListView").try_as<Strip>();
        strip = view;
        body = GetTemplateChild(L"TabContentPresenter").try_as<Controls::ContentPresenter>();
        header = GetTemplateChild(L"LeftContentPresenter").try_as<Controls::ContentPresenter>();
        footer = GetTemplateChild(L"RightContentPresenter").try_as<Controls::ContentPresenter>();
        column = GetTemplateChild(L"TabColumn").try_as<Controls::ColumnDefinition>();
        add = GetTemplateChild(L"AddButton").try_as<Controls::Button>();
        if (!acceleratorSet)
        {
            auto bind = [&](Key key, bool shift)
            {
                Input::KeyboardAccelerator accelerator;
                accelerator.Key(key);
                accelerator.Modifiers(shift ? Modifiers::Control | Modifiers::Shift : Modifiers::Control);
                accelerator.ScopeOwner(self());
                accelerator.Invoked([weak = get_weak(), key, shift](auto const&, auto const& args)
                {
                    if (auto owner = weak.get()) args.Handled(owner->shortcut(key, shift));
                });
                KeyboardAccelerators().Append(accelerator);
            };
            bind(Key::F4, false);
            bind(Key::Tab, false);
            bind(Key::Tab, true);
            acceleratorSet = true;
        }
        if (auto button = add.get())
        {
            using AP = Automation::AutomationProperties;
            if (AP::GetName(button).empty()) AP::SetName(button, bar_resource(L"TabViewAddButtonName", L"Add New Tab"));
            if (!Controls::ToolTipService::GetToolTip(button)) Controls::ToolTipService::SetToolTip(button, box_value(bar_resource(L"TabViewAddButtonTooltip", L"Add new tab")));
            auto token = button.Click([weak = get_weak()](auto const&, Xaml::RoutedEventArgs const& args)
            {
                if (auto owner = weak.get())
                {
                    owner->notify<Object>(L"Microsoft.UI.Xaml.Controls.TabView.AddTabButtonClick", args);
                    if (auto automation = owner->peer.get())
                        automation.RaiseNotificationEvent(Automation::Peers::AutomationNotificationKind::ItemAdded,
                            Automation::Peers::AutomationNotificationProcessing::MostRecent,
                            bar_resource(L"TabViewNewTabAddedNotification", L"New tab added."),
                            L"TabViewNewTabAddedNotificationActivityId");
                }
            });
            detach.emplace_back([weak = add, token] { if (auto button = weak.get()) button.Click(token); });
        }
        if (auto grid = GetTemplateChild(L"TabContainerGrid").try_as<Visual>())
        {
            auto enter = grid.PointerEntered([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->pointerInside = true;
            });
            auto exit = grid.PointerExited([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                {
                    owner->pointerInside = owner->delayResize = false;
                    owner->update_widths();
                }
            });
            detach.emplace_back([weak = make_weak(grid), enter, exit]
            {
                if (auto grid = weak.get()) { grid.PointerEntered(enter); grid.PointerExited(exit); }
            });
        }
        if (!view) return;
        if (auto tabs = view.try_as<PrimitiveStrip>()) get_self<StripImpl>(tabs)->view = self().as<View>();
        {
            Updating guard(preparing);
            auto previous = TabItems();
            configure();
            if (!TabItemsSource() && previous != view.Items())
                view.Items().ReplaceAll(mux::runtime::item_snapshot(previous));
            update(TabItemsDescriptor, Source::Inherited, view.Items());
            connect_strip(view);
            view.ApplyTemplate();
            connect_scroll();
        }
        select();
        update_content();
        update_widths();
        if (CanTearOutTabs() && IsLoaded()) watch_window(true);
    }

    void TabView::connect_strip(Strip const& view)
    {
        auto itemToken = view.Items().VectorChanged([weak = get_weak()](auto const&, Change const& args)
        {
            if (auto owner = weak.get()) owner->items_changed(args);
        });
        auto selection = view.SelectionChanged([weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) owner->selection_changed(args);
        });
        auto start = view.DragItemsStarting([weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) owner->drag_start(args);
        });
        auto end = view.DragItemsCompleted([weak = get_weak()](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) owner->drag_completed(args);
        });
        auto focus = view.GettingFocus([weak = strip](auto const&, Input::GettingFocusEventArgs const& args)
        {
            // Overlapping separators can make the adjacent tab a vertical focus candidate.
            auto direction = args.Direction();
            if (direction != Input::FocusNavigationDirection::Up && direction != Input::FocusNavigationDirection::Down) return;
            auto list = weak.get();
            auto from = args.OldFocusedElement().try_as<Tab>();
            auto to = args.NewFocusedElement().try_as<Tab>();
            if (!list || !from || !to || list.IndexFromContainer(from) < 0 || list.IndexFromContainer(to) < 0) return;
            if (args.InputDevice() == Input::FocusInputDeviceKind::GameController && list.XamlRoot())
            {
                Input::FindNextElementOptions options;
                options.ExclusionRect(bounds(list));
                options.SearchRoot(list.XamlRoot().Content());
                auto next = Input::FocusManager::FindNextElement(direction, options);
                if (!next || !args.TrySetNewFocusedElement(next)) args.Cancel(true);
            }
            else args.Cancel(true);
            args.Handled(true);
        });
        detach.emplace_back([weak = strip, itemToken, selection, start, end, focus]
        {
            if (auto view = weak.get())
            {
                view.Items().VectorChanged(itemToken);
                view.SelectionChanged(selection);
                view.DragItemsStarting(start);
                view.DragItemsCompleted(end);
                view.GettingFocus(focus);
            }
        });
        if (!view.try_as<PrimitiveStrip>())
        {
            auto over = view.DragOver([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->drag_over(args);
            });
            auto dropped = view.Drop([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->drop(args);
            });
            detach.emplace_back([weak = strip, over, dropped]
            {
                if (auto view = weak.get()) { view.DragOver(over); view.Drop(dropped); }
            });
        }
    }

    void TabView::configure()
    {
        if (auto button = add.get())
        {
            button.Visibility(IsAddTabButtonVisible() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            button.Command(AddTabButtonCommand());
            button.CommandParameter(AddTabButtonCommandParameter());
        }
        auto view = strip.get();
        if (!view) return;
        view.SelectionMode(ListViewSelectionMode::Single);
        view.CanDragItems(CanDragTabs());
        view.CanReorderItems(CanReorderTabs());
        view.AllowDrop(AllowDropTabs());
        view.ItemTemplate(TabItemTemplate());
        view.ItemTemplateSelector(TabItemTemplateSelector());
        if (TabItemsSource() && CanReorderTabs() && AllowDropTabs())
        {
            // Copy the shared transition collection before removing transitions
            // that can retain an old parent while a bound tab is being moved.
            if (auto current = view.ItemContainerTransitions())
            {
                Media::Animation::TransitionCollection filtered;
                for (auto const& transition : current)
                    if (!transition.try_as<Media::Animation::AddDeleteThemeTransition>() &&
                        !transition.try_as<Media::Animation::ContentThemeTransition>()) filtered.Append(transition);
                if (filtered.Size() != current.Size()) view.ItemContainerTransitions(filtered);
            }
        }
        if (view.ItemsSource() != TabItemsSource()) view.ItemsSource(TabItemsSource());
    }

    void TabView::replaced(Property const& key, Object const& old, Object const& value)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnPropertyChanged", true, key.name);
        Control::replaced(key, old, value);
        if (&key == &TemplateDescriptor) disconnect();
        else if (&key == &SelectedIndexDescriptor || &key == &SelectedItemDescriptor)
        {
            if (!changing)
                if (auto view = strip.get())
                {
                    if (&key == &SelectedItemDescriptor) view.SelectedItem(value);
                    else if (SelectedIndex() < int32_t(view.Items().Size())) view.SelectedIndex(SelectedIndex());
                    update_states();
                }
        }
        else if (&key == &CanTearOutTabsDescriptor) watch_window(CanTearOutTabs() && IsLoaded());
        else if (&key == &TabWidthModeDescriptor || &key == &CloseButtonOverlayModeDescriptor)
        {
            delayResize = false;
            update_widths();
            update_states();
        }
        else if (&key == &AddTabButtonCommandDescriptor || &key == &AddTabButtonCommandParameterDescriptor ||
            &key == &IsAddTabButtonVisibleDescriptor || &key == &CanDragTabsDescriptor || &key == &CanReorderTabsDescriptor ||
            &key == &AllowDropTabsDescriptor || &key == &TabItemTemplateDescriptor ||
            &key == &TabItemTemplateSelectorDescriptor || &key == &TabItemsSourceDescriptor)
        {
            configure();
            if (&key == &TabItemsSourceDescriptor) select();
            update_widths();
        }
    }

    void TabView::select()
    {
        if (auto view = strip.get())
        {
            if (ReadLocalValue(SelectedItemProperty()) != mux::runtime::unset_value() && SelectedItem())
                view.SelectedItem(SelectedItem());
            else if (SelectedIndex() < int32_t(view.Items().Size())) view.SelectedIndex(SelectedIndex());
            if (view.SelectedIndex() < 0 && view.Items().Size() && SelectedIndex() >= 0)
                view.SelectedIndex(0);
        }
    }

    bool TabView::enabled_at(int32_t i)
    {
        auto row = tab_at(i);
        if (!row && i >= 0 && uint32_t(i) < TabItems().Size()) row = TabItems().GetAt(i).try_as<Tab>();
        return !row || (row.IsEnabled() && row.Visibility() == Xaml::Visibility::Visible);
    }

    void TabView::items_changed(Change const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnItemsChanged");
        if (preparing) return;
        notify(L"Microsoft.UI.Xaml.Controls.TabView.TabItemsChanged", args);
        auto view = strip.get();
        if (!view) return;
        auto count = int32_t(view.Items().Size());
        bool removed = args.CollectionChange() == Action::ItemRemoved;
        delayResize = removed && pointerInside && args.Index() < uint32_t(count);
        if (view.SelectedIndex() >= 0)
        {
            Updating guard(changing);
            SelectedIndex(view.SelectedIndex());
            SelectedItem(view.SelectedItem());
        }
        else if (count && (removed || SelectedIndex() >= 0 || args.CollectionChange() == Action::Reset))
        {
            int32_t start = std::clamp(removed ? int32_t(args.Index()) : SelectedIndex(), 0, count - 1);
            for (int32_t i = 0; i < count; ++i)
            {
                auto index = (start + i) % count;
                if (enabled_at(index)) { view.SelectedIndex(index); break; }
            }
        }
        update_content();
        update_widths();
        update_states();
    }

    void TabView::selection_changed(Controls::SelectionChangedEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnSelectionChanged");
        auto view = strip.get();
        if (!view || preparing) return;
        {
            Updating guard(changing);
            SelectedIndex(view.SelectedIndex());
            SelectedItem(view.SelectedItem());
        }
        update_content();
        update_states();
        if (SelectedItem()) view.ScrollIntoView(SelectedItem());
        raise<Controls::SelectionChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.TabView.SelectionChanged", self(), args);
    }

    void TabView::update_content()
    {
        auto presenter = body.get();
        if (!presenter || preparing) return;
        auto tab = selected_tab();
        bool move = inside(presenter);
        auto value = tab ? tab.Content() : nullptr;
        auto blueprint = tab ? tab.ContentTemplate() : nullptr;
        auto selector = tab ? tab.ContentTemplateSelector() : nullptr;
        if (presenter.Content() == value && presenter.ContentTemplate() == blueprint &&
            presenter.ContentTemplateSelector() == selector) return;
        presenter.Content(nullptr);
        presenter.ContentTemplate(blueprint);
        presenter.ContentTemplateSelector(selector);
        presenter.Content(value);
        if (move && tab)
        {
            auto target = Input::FocusManager::FindFirstFocusableElement(presenter).try_as<Visual>();
            if (!target || !target.Focus(Xaml::FocusState::Programmatic)) tab.Focus(Xaml::FocusState::Programmatic);
        }
    }

    void TabView::close(Tab const& tab, bool pointer)
    {
        auto view = strip.get();
        if (!view || !tab || !tab.IsClosable() || view.IndexFromContainer(tab) < 0) return;
        bool focused = inside(tab);
        auto args = make_self<TabViewTabCloseRequestedEventArgs>(view.ItemFromContainer(tab), tab)
            .as<Controls::TabViewTabCloseRequestedEventArgs>();
        delayResize = pointer && pointerInside;
        notify(L"Microsoft.UI.Xaml.Controls.TabView.TabCloseRequested", args);
        get_self<TabViewItem>(tab)->raise_close(args);
        if (focused && view.IndexFromContainer(tab) < 0)
        {
            if (auto next = selected_tab()) next.Focus(Xaml::FocusState::Keyboard);
            else if (auto button = add.get()) button.Focus(Xaml::FocusState::Keyboard);
        }
        update_widths();
    }

    bool TabView::shortcut(Key key, bool reverse)
    {
        if (key == Key::F4)
        {
            auto tab = selected_tab();
            if (!tab || !tab.IsClosable()) return false;
            close(tab, false);
            return true;
        }
        if (key != Key::Tab) return false;
        int32_t count = int32_t(TabItems().Size());
        for (int32_t step = 1; step <= count; ++step)
        {
            auto index = (SelectedIndex() + (reverse ? -step : step) + 2 * count) % count;
            if (!enabled_at(index)) continue;
            SelectedIndex(index);
            return true;
        }
        return false;
    }

    void TabView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnKeyDown");
        if (args.Handled()) return;
        auto key = args.Key();
        if ((GetKeyState(VK_CONTROL) & 0x8000) && !(GetKeyState(VK_MENU) & 0x8000))
            args.Handled(shortcut(key, (GetKeyState(VK_SHIFT) & 0x8000) != 0));
        else if (args.OriginalSource() == add.get() && (key == Key::Left || key == Key::Right))
            args.Handled(move_focus((key == Key::Right) != (FlowDirection() == Xaml::FlowDirection::RightToLeft)));
        if (!args.Handled()) Control::OnKeyDown(args);
    }

    bool TabView::move_focus(bool forward)
    {
        if (!XamlRoot()) return false;
        auto current = Input::FocusManager::GetFocusedElement(XamlRoot()).try_as<Controls::Control>();
        std::vector<Controls::Control> order;
        auto append = [&](Controls::Control const& control)
        {
            if (control && control.IsEnabled() && control.Visibility() == Xaml::Visibility::Visible) order.push_back(control);
        };
        for (int32_t i = 0; i < int32_t(TabItems().Size()); ++i)
            if (auto tab = tab_at(i); tab && enabled_at(i))
            {
                append(tab);
                append(get_self<TabViewItem>(tab)->closeButton.get());
            }
        append(add.get());
        auto found = std::find(order.begin(), order.end(), current);
        if (found == order.end()) return false;
        auto count = int32_t(order.size());
        auto next = order[(int32_t(found - order.begin()) + count + (forward ? 1 : -1)) % count];
        auto stop = next.IsTabStop();
        next.IsTabStop(true);
        auto result = next.Focus(Xaml::FocusState::Keyboard);
        next.IsTabStop(stop);
        return result;
    }

    void TabView::move_to(Tab const& tab, int32_t target)
    {
        auto view = strip.get();
        if (!view || !CanReorderTabs()) return;
        auto old = view.IndexFromContainer(tab);
        if (old < 0 || target == old || target < 0 || target >= int32_t(view.Items().Size())) return;
        auto items = TabItemsSource() ? TabItemsSource().try_as<Vector>() : TabItems();
        if (!items) return;
        auto value = items.GetAt(old);
        items.RemoveAt(old);
        items.InsertAt(target, value);
        SelectedIndex(target);
    }

    void TabView::reorder(Tab const& tab, bool forward)
    {
        if (auto view = strip.get())
        {
            auto target = view.IndexFromContainer(tab) + (forward ? 1 : -1);
            move_to(tab, target);
            if (auto next = tab_at(target)) next.Focus(Xaml::FocusState::Keyboard);
        }
    }

    void TabView::drag_start(Controls::DragItemsStartingEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnDragItemsStarting");
        if (!args.Items().Size()) return;
        auto item = args.Items().GetAt(0);
        auto tab = tab_for(item);
        dragging.set(tab);
        notify(L"Microsoft.UI.Xaml.Controls.TabView.TabDragStarting",
            make_self<TabViewTabDragStartingEventArgs>(args, item, tab).as<Controls::TabViewTabDragStartingEventArgs>());
        if (args.Cancel() || !args.Items().Size()) dragging.set(nullptr);
        update_states();
    }

    void TabView::drag_completed(Controls::DragItemsCompletedEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"TabView", L"OnDragItemsCompleted");
        auto tab = dragging.get();
        dragging.set(nullptr);
        if (args.Items().Size())
        {
            auto item = args.Items().GetAt(0);
            if (!tab) tab = tab_for(item);
            if (auto view = strip.get(); view && SelectedItem()) view.ScrollIntoView(SelectedItem());
            notify(L"Microsoft.UI.Xaml.Controls.TabView.TabDragCompleted",
                make_self<TabViewTabDragCompletedEventArgs>(args, item, tab).as<Controls::TabViewTabDragCompletedEventArgs>());
            if (args.DropResult() == winrt::Windows::ApplicationModel::DataTransfer::DataPackageOperation::None)
                notify(L"Microsoft.UI.Xaml.Controls.TabView.TabDroppedOutside",
                    make_self<TabViewTabDroppedOutsideEventArgs>(item, tab).as<Controls::TabViewTabDroppedOutsideEventArgs>());
        }
        update_states();
    }

    void TabView::drag_over(Xaml::DragEventArgs const& args)
    {
        raise<Xaml::DragEventHandler>(L"Microsoft.UI.Xaml.Controls.TabView.TabStripDragOver", self(), args);
    }

    void TabView::drop(Xaml::DragEventArgs const& args)
    {
        if (!args.Handled()) raise<Xaml::DragEventHandler>(L"Microsoft.UI.Xaml.Controls.TabView.TabStripDrop", self(), args);
        external_drag(false);
    }

    void TabView::external_drag(bool value)
    {
        if (std::exchange(dragOver, value) != value) update_widths();
    }
}
