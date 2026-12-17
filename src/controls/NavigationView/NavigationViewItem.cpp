// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_NAVIGATIONVIEW_1)
    NavigationViewItem::NavigationViewItem()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::NavigationViewItem>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }
#elif defined(WINUI_XAML_NAVIGATIONVIEW_2)
    Controls::NavigationView NavigationViewItem::navigation_view()
    {
        if (auto owner = topOwner.get()) return owner;
        for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
            if (auto view = parent.try_as<Controls::NavigationView>()) return view;
        if (auto owner = flyout_parent()) return get_self<NavigationViewItem>(owner)->navigation_view();
        return nullptr;
    }

    Controls::NavigationViewItem NavigationViewItem::flyout_parent()
    {
        auto owner = host();
        if (!owner || owner->overlays.empty()) return nullptr;
        auto root = self();
        while (auto parent = node(root).visual_parent()) root = parent;
        for (auto const& layer : owner->overlays)
        {
            if (layer.presenter != root) continue;
            for (auto target = layer.flyout.Target().try_as<Visual>(); target; target = node(target).visual_parent())
                if (auto item = target.try_as<Controls::NavigationViewItem>(); item &&
                    get_self<NavigationViewItem>(item)->childFlyout.get() == layer.flyout)
                    return item;
        }
        return nullptr;
    }

    bool NavigationViewItem::uses_top_child_flyout()
    {
        auto owner = topOwner.get();
        return owner && !inTopOverflow && owner.PaneDisplayMode() == NavigationViewPaneDisplayMode::Top;
    }

    bool NavigationViewItem::has_children(Controls::NavigationViewItem const& item)
    {
        if (!item) return false;
        if (item.HasUnrealizedChildren() || item.MenuItems().Size()) return true;
        if (auto view = get_self<NavigationViewItem>(item)->childItems.get()) return view.Count() != 0;
        if (auto source = item.MenuItemsSource())
        {
            if (auto items = source.try_as<Items>()) return items.Size() != 0;
            if (auto view = source.try_as<Controls::ItemsSourceView>()) return view.Count() != 0;
            return Controls::ItemsSourceView(source).Count() != 0;
        }
        return false;
    }
#elif defined(WINUI_XAML_NAVIGATIONVIEW_3)
    void NavigationViewItem::update_state(bool transitions)
    {
        auto owner = navigation_view();
        auto top = owner && owner.PaneDisplayMode() == NavigationViewPaneDisplayMode::Top && !flyout_parent();
        Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(),
            top ? (inTopOverflow ? L"OnTopNavigationOverflow" : L"OnTopNavigationPrimary") : L"OnLeftNavigation", transitions);
        if (IsExpanded() || childFlyout.get()) update_children(false);
    }

    Object NavigationViewItem::initial(Property const& key)
    {
        if (&key != &MenuItemsDescriptor) return NavigationViewItemBase::initial(key);
        if (!menu.get())
        {
            auto items = make_self<Menu>();
            items->changed = [weak = get_weak()](auto const& previous, auto const&)
            {
                if (auto item = weak.get(); item && !item->MenuItemsSource())
                {
                    clear_removed_selection(*item, previous);
                    item->update_children(true);
                }
            };
            menu.set(items.as<Items>());
        }
        return menu.get();
    }

    void NavigationViewItem::OnApplyTemplate()
    {
        // The template defers the child repeater until this item can have children.
        if (MenuItemsSource() || HasUnrealizedChildren() || (menu.get() && menu.get().Size()))
            update_children(false);
    }

    void NavigationViewItem::watch_children(Object const& source)
    {
        auto view = source.try_as<Controls::ItemsSourceView>();
        if (source && !view) view = Controls::ItemsSourceView(source);
        Controls::ItemsSourceView::CollectionChanged_revoker changed;
        if (view)
            changed = view.CollectionChanged(auto_revoke, [weak = get_weak()](auto const& sender, auto const&)
            {
                auto item = weak.get();
                if (!item || item->childItems.get() != sender) return;
                if (auto owner = item->selectedDescendantOwner.get(); owner &&
                    get_self<NavigationView>(owner)->selectionGeneration == item->descendantSelectionGeneration)
                    clear_missing_selection(owner);
                if (item->childItems.get() == sender) item->update_children(false);
            });
        if (MenuItemsSource() != source) return;
        childItems.set(view);
        childItemsChanged = std::move(changed);
    }

    void NavigationViewItem::update_children(bool sourceChanged)
    {
        if (!applied || !Template()) return;
        auto expanded = IsExpanded();
        if (auto presenter = GetTemplateChild(L"NavigationViewItemPresenter").try_as<Controls::Control>())
        {
            auto state = !has_children(self().as<Controls::NavigationViewItem>()) ? L"ChevronHidden" :
                expanded ? L"ChevronVisibleOpen" : L"ChevronVisibleClosed";
            Xaml::VisualStateManager::GoToState(presenter, state, !sourceChanged);
        }
        if (auto host = GetTemplateChild(L"NavigationViewItemMenuItemsHost").try_as<Controls::ItemsRepeater>())
        {
            if (expanded && (sourceChanged || !host.ItemsSource()))
            {
                if (auto source = childItems.get()) host.ItemsSource(source);
                else host.ItemsSource(Controls::ItemsSourceView(MenuItems()));
            }
            else if (sourceChanged && !expanded) host.ItemsSource(nullptr);
            // Expanding handlers can populate the list before the repeater becomes visible.
            if (!sourceChanged) host.Visibility(IsExpanded() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            update_child_flyout(host);
        }
    }

    void NavigationViewItem::update_child_flyout(Controls::ItemsRepeater const& repeater)
    {
        auto anchor = GetTemplateChild(L"NVIRootGrid").try_as<Controls::Grid>();
        if (!anchor) return;
        auto flyout = Controls::Primitives::FlyoutBase::GetAttachedFlyout(anchor).try_as<Controls::Flyout>();
        auto content = flyout ? flyout.Content().try_as<Xaml::FrameworkElement>() : nullptr;
        auto popupGrid = content ? content.FindName(L"FlyoutContentGrid").try_as<Controls::Grid>() : nullptr;
        if (!popupGrid) return;

        auto useFlyout = uses_top_child_flyout();
        auto from = useFlyout ? anchor.Children() : popupGrid.Children();
        auto to = useFlyout ? popupGrid.Children() : anchor.Children();
        uint32_t index{};
        if (from.IndexOf(repeater, index))
        {
            from.RemoveAt(index);
            try { to.Append(repeater); }
            catch (...) { from.InsertAt(index, repeater); throw; }
        }
        if (!useFlyout || !IsExpanded() || !has_children(self().as<Controls::NavigationViewItem>()))
        {
            if (flyout.IsOpen()) flyout.Hide();
            return;
        }
        if (childFlyout.get() != flyout)
        {
            childFlyout = make_weak(flyout.as<Controls::Primitives::FlyoutBase>());
            auto weak = get_weak();
            childFlyoutClosed = flyout.Closed(auto_revoke, [weak](auto const& sender, auto const&)
            {
                if (auto item = weak.get(); item && item->childFlyout.get() == sender && item->IsExpanded())
                    item->IsExpanded(false);
            });
            childFlyoutPointer = popupGrid.PointerReleased(auto_revoke, [weak](auto const&, auto const& args)
            {
                if (auto item = weak.get())
                    if (auto owner = item->navigation_view()) get_self<NavigationView>(owner)->OnPointerReleased(args);
            });
            childFlyoutKey = popupGrid.KeyDown(auto_revoke, [weak](auto const&, auto const& args)
            {
                auto key = args.Key();
                if (key != Key::Enter && key != Key::Space && args.OriginalKey() != Key::GamepadA) return;
                if (auto item = weak.get())
                    if (auto owner = item->navigation_view()) get_self<NavigationView>(owner)->OnKeyDown(args);
            });
        }
        if (!flyout.IsOpen())
            if (auto queue = DispatcherQueue())
                queue.TryEnqueue([weak = get_weak(), target = make_weak(anchor), popup = make_weak(flyout), generation = expansionGeneration]
                {
                    auto item = weak.get();
                    auto root = target.get();
                    auto flyout = popup.get();
                    if (item && root && root.XamlRoot() && flyout && item->childFlyout.get() == flyout &&
                        item->expansionGeneration == generation && item->IsExpanded() && item->uses_top_child_flyout() &&
                        has_children(item->self().as<Controls::NavigationViewItem>()) &&
                        Controls::Primitives::FlyoutBase::GetAttachedFlyout(root) == flyout)
                        flyout.ShowAt(root);
                });
    }

    void NavigationViewItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        NavigationViewItemBase::replaced(key, old, next);
        if (&key == &MenuItemsSourceDescriptor)
        {
            watch_children(next);
            if (MenuItemsSource() == next)
                clear_removed_selection(*this, menu_snapshot(old ? old : MenuItems()));
        }
        if (&key == &MenuItemsSourceDescriptor || &key == &HasUnrealizedChildrenDescriptor) update_children(true);
        if (&key != &IsExpandedDescriptor) return;
        auto generation = ++expansionGeneration;
        auto expanded = IsExpanded();
        if (auto current = peer.get(); current && Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
        {
            using State = Automation::ExpandCollapseState;
            current.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(),
                box_value(expanded ? State::Collapsed : State::Expanded),
                box_value(expanded ? State::Expanded : State::Collapsed));
        }
        if (generation != expansionGeneration) return;
        auto view = navigation_view();
        auto container = self().as<Controls::NavigationViewItemBase>();
        if (view && expanded)
        {
            using Args = Controls::NavigationViewItemExpandingEventArgs;
            get_self<NavigationView>(view)->raise<TypedEventHandler<Controls::NavigationView, Args>>(
                L"Microsoft.UI.Xaml.Controls.NavigationView.Expanding", view,
                make<NavigationViewItemExpandingEventArgs>(view, container));
        }
        if (generation != expansionGeneration) return;
        update_children(false);
        if (view && !expanded && generation == expansionGeneration)
        {
            using Args = Controls::NavigationViewItemCollapsedEventArgs;
            get_self<NavigationView>(view)->raise<TypedEventHandler<Controls::NavigationView, Args>>(
                L"Microsoft.UI.Xaml.Controls.NavigationView.Collapsed", view,
                make<NavigationViewItemCollapsedEventArgs>(view, container));
        }
    }
#elif defined(WINUI_XAML_NAVIGATIONVIEW_4)
    NavigationViewItem::Peer NavigationViewItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::NavigationViewItemAutomationPeer(self().as<Controls::NavigationViewItem>());
    }
#else
#include "Controls.NavigationViewItem.factory.g.inl"
#endif
