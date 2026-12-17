// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_TOPNAVIGATION)
    void NavigationView::connect_top_navigation()
    {
        if (topActive || PaneDisplayMode() != NavigationViewPaneDisplayMode::Top) return;
        auto primary = GetTemplateChild(L"TopNavMenuItemsHost").try_as<Controls::ItemsRepeater>();
        auto button = GetTemplateChild(L"TopNavOverflowButton").try_as<Controls::Button>();
        auto overflow = GetTemplateChild(L"TopNavMenuItemsOverflowHost").try_as<Controls::ItemsRepeater>();
        if (!primary || !button || !overflow) return;

        topActive = true;
        primaryHost = primary;
        overflowHost = overflow;
        overflowButton = button;
        for (auto const& item : MenuItems())
            if (auto child = item.try_as<Controls::NavigationViewItemBase>(); child && node(child).visual_parent() == self())
                orphan(child);
        if (auto flyout = button.Flyout()) flyout.OverlayInputPassThroughElement(button);
        auto weak = get_weak();
        overflowPointer = overflow.PointerReleased(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) owner->OnPointerReleased(args);
        });
        overflowKey = overflow.KeyDown(auto_revoke, [weak](auto const&, auto const& args)
        {
            if (auto owner = weak.get()) owner->OnKeyDown(args);
        });
        watch_menu_source();
    }

    void NavigationView::disconnect_top_navigation()
    {
        if (!std::exchange(topActive, false)) return;
        overflowPointer.revoke();
        overflowKey.revoke();
        topSourceChanged.revoke();
        topSource.set(nullptr);
        if (auto part = primaryHost.get()) part.ItemsSource(nullptr);
        if (auto part = overflowHost.get()) part.ItemsSource(nullptr);
        if (auto button = overflowButton.get())
            if (auto flyout = button.Flyout()) flyout.Hide();
        for (auto const& entry : topItems)
            if (auto item = entry->container.get().try_as<Controls::NavigationViewItem>())
            {
                auto impl = get_self<NavigationViewItem>(item);
                impl->topOwner = {};
                impl->inTopOverflow = false;
            }
        topItems.clear();
        topPrimary.clear();
        primaryHost = {};
        overflowHost = {};
        overflowButton = {};
        for (auto const& item : MenuItems())
            if (auto child = item.try_as<Controls::NavigationViewItemBase>())
            {
                validate_child(child);
                adopt(child);
                if (auto nav = child.try_as<Controls::NavigationViewItem>()) get_self<NavigationViewItem>(nav)->update_state(false);
            }
        auto settings = get_self<NavigationViewTemplateSettings>(TemplateSettings());
        settings->update(settings->OverflowButtonVisibilityDescriptor, Source::Inherited, box_value(Xaml::Visibility::Collapsed));
    }

    void NavigationView::watch_menu_source()
    {
        if (!topActive) return;
        topSourceChanged.revoke();
        auto source = MenuItemsSource();
        Controls::ItemsSourceView view{ nullptr };
        if (source)
        {
            view = source.try_as<Controls::ItemsSourceView>();
            if (!view) view = Controls::ItemsSourceView(source);
            topSourceChanged = view.CollectionChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->invalidate_top_menu();
            });
        }
        topSource.set(view);
        invalidate_top_menu();
    }

    void NavigationView::invalidate_top_menu()
    {
        topItemsDirty = true;
        InvalidateMeasure();
    }

    NavigationView::Object NavigationView::model_from_top_container(Controls::NavigationViewItemBase const& container)
    {
        if (topActive && container)
            for (auto const& entry : topItems)
                if (entry->container.get() == container) return entry->model.get();
        return container;
    }

    void NavigationView::measure_top_navigation(Size const& available)
    {
        if (!topActive) return;
        auto primary = primaryHost.get();
        auto overflow = overflowHost.get();
        auto button = overflowButton.get();
        if (!primary || !overflow || !button) return;
        const auto unbounded = Size{ std::numeric_limits<float>::infinity(), available.Height };
        auto measure = [&](Visual const& element)
        {
            element.Measure(unbounded);
            return element.DesiredSize().Width;
        };

        if (std::exchange(topItemsDirty, false))
        {
            primary.ItemsSource(nullptr);
            overflow.ItemsSource(nullptr);
            for (auto const& entry : topItems)
                if (auto item = entry->container.get().try_as<Controls::NavigationViewItem>())
                    get_self<NavigationViewItem>(item)->topOwner = {};
            topItems.clear();
            topPrimary.clear();
            auto append = [&](Object const& model)
            {
                auto container = model.try_as<Controls::NavigationViewItemBase>();
                if (!container)
                {
                    Controls::NavigationViewItem item;
                    item.Content(model);
                    item.ContentTemplate(MenuItemTemplate());
                    item.ContentTemplateSelector(MenuItemTemplateSelector());
                    container = item;
                }
                auto entry = std::make_unique<TopEntry>(tracking);
                entry->model.set(model);
                entry->container.set(container);
                container.IsSelected(model == SelectedItem());
                if (auto item = container.try_as<Controls::NavigationViewItem>())
                {
                    auto impl = get_self<NavigationViewItem>(item);
                    impl->topOwner = make_weak(self().as<Controls::NavigationView>());
                    impl->inTopOverflow = false;
                    impl->update_state(false);
                }
                topItems.push_back(std::move(entry));
            };
            if (auto source = topSource.get())
                for (int32_t index = 0; index < source.Count(); ++index) append(source.GetAt(index));
            else
                for (auto const& item : MenuItems()) append(item);
        }

        // Measure the template's fixed controls separately. The primary repeater
        // only knows about its current partition and cannot tell us how much fits.
        float chrome{};
        if (auto grid = GetTemplateChild(L"TopNavGrid").try_as<Controls::Grid>())
        {
            auto columns = grid.ColumnDefinitions();
            std::vector<float> widths(columns.Size());
            auto skip = GetTemplateChild(L"TopNavPrimaryScrollHost");
            for (uint32_t i = 0; i < columns.Size(); ++i)
            {
                auto column = columns.GetAt(i);
                auto width = column.Width();
                widths[i] = float(width.GridUnitType == Xaml::GridUnitType::Pixel ? width.Value : column.MinWidth());
            }
            for (auto const& child : grid.Children())
            {
                if (child == skip || child == primary || child == button) continue;
                auto element = child.try_as<Element>();
                if (!element) continue;
                auto column = Controls::Grid::GetColumn(element);
                if (column < 0 || size_t(column) >= widths.size()) continue;
                if (element.Name() == L"TopPaneAutoSuggestArea" && !AutoSuggestBox()) continue;
                widths[column] = std::max(widths[column], measure(child));
            }
            auto margin = grid.Margin();
            chrome = float(margin.Left + margin.Right) + std::accumulate(widths.begin(), widths.end(), 0.f);
        }

        std::vector<float> widths;
        float total{};
        size_t selected = topItems.size();
        auto current = SelectedItem();
        for (auto const& entry : topItems)
        {
            if (current && entry->model.get() == current) selected = widths.size();
            auto width = measure(entry->container.get());
            total += width;
            widths.push_back(width);
        }
        auto state = get_self<NavigationViewTemplateSettings>(TemplateSettings());
        auto set_more = [&](bool visible)
        {
            auto value = visible ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed;
            state->update(state->OverflowButtonVisibilityDescriptor, Source::Inherited, box_value(value));
        };
        std::vector<bool> next(widths.size(), true);
        bool needsMore = widths.size() > 1 && total > available.Width - chrome;
        set_more(needsMore);
        if (needsMore)
        {
            auto space = available.Width - chrome - measure(button);
            std::fill(next.begin(), next.end(), false);
            auto keep = selected < widths.size() ? selected : size_t{};
            next[keep] = true;
            space -= widths[keep];
            for (size_t i = 0; i < widths.size(); ++i)
            {
                if (i == keep) continue;
                if (widths[i] > space) break;
                next[i] = true;
                space -= widths[i];
            }
        }
        if (next == topPrimary) return;
        topPrimary = next;

        // Release elements from both repeaters before assigning the new groups.
        primary.ItemsSource(nullptr);
        overflow.ItemsSource(nullptr);
        std::vector<Object> main, more;
        for (size_t i = 0; i < topItems.size(); ++i)
        {
            auto container = topItems[i]->container.get();
            if (auto item = container.try_as<Controls::NavigationViewItem>())
            {
                auto impl = get_self<NavigationViewItem>(item);
                impl->inTopOverflow = !next[i];
                impl->update_state(false);
            }
            (next[i] ? main : more).push_back(container);
        }
        primary.ItemsSource(single_threaded_vector(std::move(main)));
        overflow.ItemsSource(single_threaded_vector(std::move(more)));
        if (!needsMore)
            if (auto flyout = button.Flyout()) flyout.Hide();
    }
#else
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationView.h"
#include "Controls.NavigationViewBackRequestedEventArgs.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewPaneClosingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SplitView/SplitView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewDisplayModeChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItem.h"
#include "Controls.NavigationViewItemBase.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItemCollapsedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItemExpandingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItemInvokedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/NavigationViewItemPresenter/NavigationViewItemPresenter.h"
#include "Controls.Primitives.NavigationViewItemPresenterTemplateSettings.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewSelectionChangedEventArgs.h"
#include "Controls.NavigationViewTemplateSettings.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/NavigationViewAutomationPeer/NavigationViewAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/NavigationViewItemAutomationPeer/NavigationViewItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using namespace winrt::Windows::Foundation;

    NavigationView::NavigationView()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::NavigationView>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

#define WINUI_XAML_NAVIGATIONVIEW_1
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItem.cpp"
#undef WINUI_XAML_NAVIGATIONVIEW_1

    NavigationView::Peer NavigationView::OnCreateAutomationPeer()
    {
        return Automation::Peers::NavigationViewAutomationPeer(self().as<Controls::NavigationView>());
    }

    using Items = Collections::IVector<Object>;
    using Menu = ObjectVector<Object>;

    namespace
    {
        using Ancestors = std::vector<Controls::NavigationViewItem>;
        thread_local NavigationView* selectionRemovedFrom{};

        std::vector<Object> menu_snapshot(Object const& source)
        {
            std::vector<Object> items;
            if (auto view = source.try_as<Controls::ItemsSourceView>())
            {
                const auto count = view.Count();
                items.reserve(count);
                for (int32_t index = 0; index < count; ++index) items.push_back(view.GetAt(index));
            }
            else items = item_snapshot(source);
            return items;
        }

        bool find_ancestors(std::vector<Object> const& items, Object const& selected, Ancestors& path,
            std::set<Controls::NavigationViewItem>& visited)
        {
            for (auto const& candidate : items)
            {
                if (candidate == selected) return true;
                auto parent = candidate.try_as<Controls::NavigationViewItem>();
                if (!parent || !visited.insert(parent).second) continue;
                path.push_back(parent);
                auto children = get_self<NavigationViewItem>(parent)->childItems.get();
                auto source = children ? children : parent.MenuItemsSource();
                if (find_ancestors(menu_snapshot(source ? source : parent.MenuItems()), selected, path, visited)) return true;
                path.pop_back();
            }
            return false;
        }

        bool find_selection(NavigationView& navigation, Object const& item, Ancestors& ancestors)
        {
            if (!item) return false;
            std::set<Controls::NavigationViewItem> visited;
            auto menu = navigation.MenuItemsSource();
            if (find_ancestors(menu_snapshot(menu ? menu : navigation.MenuItems()), item, ancestors, visited)) return true;
            auto footer = navigation.FooterMenuItemsSource();
            return find_ancestors(menu_snapshot(footer ? footer : navigation.FooterMenuItems()), item, ancestors, visited);
        }

        Ancestors ancestors_of(NavigationView& navigation, Object const& item)
        {
            Ancestors ancestors;
            find_selection(navigation, item, ancestors);
            return ancestors;
        }

        void clear_missing_selection(Controls::NavigationView const& view)
        {
            if (!view || !view.SelectedItem()) return;
            auto selected = view.SelectedItem();
            auto owner = get_self<NavigationView>(view);
            Ancestors current;
            if (find_selection(*owner, selected, current) || view.SelectedItem() != selected) return;
            struct Restore
            {
                NavigationView* previous;
                ~Restore() { selectionRemovedFrom = previous; }
            } restore{ std::exchange(selectionRemovedFrom, owner) };
            view.SelectedItem(nullptr);
        }

        void clear_removed_selection(NavigationViewItem& parent, std::vector<Object> const& previousChildren)
        {
            auto view = parent.navigation_view();
            if (!view)
            {
                view = parent.selectedDescendantOwner.get();
                if (!view || get_self<NavigationView>(view)->selectionGeneration != parent.descendantSelectionGeneration) return;
            }
            if (!view || !view.SelectedItem()) return;
            Ancestors previous;
            std::set<Controls::NavigationViewItem> visited;
            if (find_ancestors(previousChildren, view.SelectedItem(), previous, visited))
                clear_missing_selection(view);
        }
    }

#define WINUI_XAML_NAVIGATIONVIEW_2
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItem.cpp"
#undef WINUI_XAML_NAVIGATIONVIEW_2

    void NavigationView::Expand(Controls::NavigationViewItem const& item)
    {
        if (NavigationViewItem::has_children(item)) item.IsExpanded(true);
    }

    void NavigationView::Collapse(Controls::NavigationViewItem const& item)
    {
        if (NavigationViewItem::has_children(item)) item.IsExpanded(false);
    }

#define WINUI_XAML_NAVIGATIONVIEW_3
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItem.cpp"
#undef WINUI_XAML_NAVIGATIONVIEW_3

    Object NavigationView::initial(Property const& key)
    {
        if (&key == &TemplateSettingsDescriptor)
        {
            if (!settings.get())
            {
                settings.set(make<NavigationViewTemplateSettings>());
                update_settings();
            }
            return settings.get();
        }
        if (&key != &MenuItemsDescriptor && &key != &FooterMenuItemsDescriptor) return ContentControl::initial(key);
        auto& list = &key == &MenuItemsDescriptor ? menu : footer;
        if (!list.get())
        {
            auto items = make_self<Menu>();
            items->validate = [weak = get_weak()](auto const& old, auto const& next)
            {
                if (auto owner = weak.get())
                {
                    std::set<Visual> seen;
                    for (auto& item : next)
                    {
                        if (auto child = item.template try_as<Controls::NavigationViewItemBase>())
                        {
                            if (!seen.insert(child).second) throw hresult_invalid_argument();
                            if (std::find(old.begin(), old.end(), item) == old.end()) owner->validate_child(child);
                        }
                    }
                }
            };
            items->changed = [weak = get_weak(), isMenu = &key == &MenuItemsDescriptor](auto const& old, auto const& next)
            {
                if (auto owner = weak.get())
                {
                    if (isMenu && owner->topActive)
                    {
                        owner->invalidate_top_menu();
                        if (!owner->MenuItemsSource() && std::find(next.begin(), next.end(), owner->SelectedItem()) == next.end())
                            owner->SelectedItem(nullptr);
                        return;
                    }
                    for (auto& item : old)
                        if (std::find(next.begin(), next.end(), item) == next.end())
                        {
                            if (auto child = item.template try_as<Controls::NavigationViewItemBase>()) owner->orphan(child);
                            if (owner->SelectedItem() == item) owner->SelectedItem(nullptr);
                        }
                    for (auto& item : next)
                        if (std::find(old.begin(), old.end(), item) == old.end())
                            if (auto child = item.template try_as<Controls::NavigationViewItemBase>()) owner->adopt(child);
                }
            };
            list.set(items.as<Items>());
        }
        return list.get();
    }

    void NavigationView::disconnect_pane()
    {
        disconnect_top_navigation();
        paneOpening.revoke();
        paneOpened.revoke();
        paneClosing.revoke();
        paneClosed.revoke();
        backClick.revoke();
        closeClick.revoke();
        toggleClick.revoke();
        paneToggleLabel.clear();
        rootSplit = nullptr;
    }

    void NavigationView::OnApplyTemplate()
    {
        disconnect_pane();
        if (!Template()) return;

        auto weak = get_weak();
        if (auto split = GetTemplateChild(L"RootSplitView").try_as<Controls::SplitView>())
        {
            if (split.IsPaneOpen() != IsPaneOpen()) split.IsPaneOpen(IsPaneOpen());
            rootSplit = split;
            auto forward = [weak](std::wstring_view name)
            {
                return [weak, name](Controls::SplitView const& source, Object const&)
                {
                    if (auto view = weak.get(); view && source == view->rootSplit.get())
                    {
                        if (view->IsPaneOpen() != source.IsPaneOpen()) view->IsPaneOpen(source.IsPaneOpen());
                        view->notify_pane(name);
                    }
                };
            };
            paneOpening = split.PaneOpening(auto_revoke, forward(L"Microsoft.UI.Xaml.Controls.NavigationView.PaneOpening"));
            paneOpened = split.PaneOpened(auto_revoke, forward(L"Microsoft.UI.Xaml.Controls.NavigationView.PaneOpened"));
            paneClosed = split.PaneClosed(auto_revoke, forward(L"Microsoft.UI.Xaml.Controls.NavigationView.PaneClosed"));
            paneClosing = split.PaneClosing(auto_revoke,
                [weak](Controls::SplitView const& source, Controls::SplitViewPaneClosingEventArgs const& args)
                {
                    if (auto view = weak.get(); view && source == view->rootSplit.get())
                    {
                        // Light dismiss leaves both properties true until all handlers have run.
                        if (!source.IsPaneOpen() && view->IsPaneOpen()) view->IsPaneOpen(false);
                        view->notify_closing(args);
                    }
                });
        }
        auto describe = [](Controls::Button const& part, hstring const& name, hstring const& tip)
        {
            if (Automation::AutomationProperties::GetName(part).empty()) Automation::AutomationProperties::SetName(part, name);
            if (!Controls::ToolTipService::GetToolTip(part)) Controls::ToolTipService::SetToolTip(part, box_value(tip));
        };
        if (auto search = GetTemplateChild(L"PaneAutoSuggestButton").try_as<Controls::Button>())
        {
            auto name = localized_string(L"NavigationViewSearchButtonName", L"Click to search");
            describe(search, name, name);
        }
        if (auto more = GetTemplateChild(L"TopNavOverflowButton").try_as<Controls::Button>())
        {
            describe(more, localized_string(L"NavigationOverflowButtonName", L"More"),
                localized_string(L"NavigationOverflowButtonToolTip", L"More"));
            auto content = more.Content();
            if (!content || unbox_value_or<hstring>(content, hstring{}) == L"More")
                more.Content(box_value(localized_string(L"NavigationOverflowButtonText", L"More")));
        }
        if (auto back = GetTemplateChild(L"NavigationViewBackButton").try_as<Controls::Button>())
        {
            describe(back, localized_string(L"NavigationBackButtonName", L"Back"),
                localized_string(L"NavigationBackButtonToolTip", L"Back"));
            backClick = back.Click(auto_revoke, [weak](auto const&, auto const&)
            {
                if (auto view = weak.get()) view->request_back();
            });
        }
        auto toggle = [weak](auto const&, auto const&)
        {
            if (auto view = weak.get()) view->IsPaneOpen(!view->IsPaneOpen());
        };
        if (auto button = GetTemplateChild(L"TogglePaneButton").try_as<Controls::Button>())
            toggleClick = button.Click(auto_revoke, toggle);
        if (auto close = GetTemplateChild(L"NavigationViewCloseButton").try_as<Controls::Button>())
        {
            describe(close, localized_string(L"NavigationCloseButtonName", L"Close"),
                localized_string(L"NavigationButtonOpenName", L"Close Navigation"));
            closeClick = close.Click(auto_revoke, toggle);
        }
        connect_top_navigation();
        update_settings();
    }

    void NavigationView::request_back()
    {
        using Args = Controls::NavigationViewBackRequestedEventArgs;
        raise<TypedEventHandler<Controls::NavigationView, Args>>(
            L"Microsoft.UI.Xaml.Controls.NavigationView.BackRequested",
            self().as<Controls::NavigationView>(), make<NavigationViewBackRequestedEventArgs>());
    }

    void NavigationView::notify_pane(std::wstring_view name)
    {
        raise<TypedEventHandler<Controls::NavigationView, Object>>(name, self().as<Controls::NavigationView>(), Object{ nullptr });
    }

    bool NavigationView::notify_closing(Controls::SplitViewPaneClosingEventArgs const& args)
    {
        auto eventArgs = make<NavigationViewPaneClosingEventArgs>(args);
        raise<TypedEventHandler<Controls::NavigationView, Controls::NavigationViewPaneClosingEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.NavigationView.PaneClosing", self().as<Controls::NavigationView>(), eventArgs);
        return eventArgs.Cancel();
    }

    bool NavigationView::try_dismiss()
    {
        if (!IsPaneOpen() || dismissing) return false;
        if (auto split = rootSplit.get()) return get_self<SplitView>(split)->try_dismiss();
        if (DisplayMode() == NavigationViewDisplayMode::Expanded) return false;
        auto generation = paneGeneration;
        dismissing = true;
        try
        {
            if (!notify_closing(nullptr) && generation == paneGeneration) IsPaneOpen(false);
        }
        catch (...)
        {
            dismissing = false;
            throw;
        }
        dismissing = false;
        return !IsPaneOpen();
    }

    void NavigationView::set_pane_for_interaction(bool open)
    {
        if (IsPaneOpen() == open) return;
        auto previous = std::exchange(adapting, true);
        try { IsPaneOpen(open); }
        catch (...) { adapting = previous; throw; }
        adapting = previous;
    }

    void NavigationView::pane_changed()
    {
        auto generation = ++paneGeneration;
        auto open = IsPaneOpen();
        if (open) forceClosed = false;
        else if (!adapting && !dismissing)
        {
            // A resize or light dismiss closes the SplitView first. Only explicit closes
            // should keep the pane closed when the view next switches to Expanded.
            auto split = rootSplit.get();
            forceClosed = !split || split.IsPaneOpen();
        }
        update_settings();
        if (generation != paneGeneration) return;
        if (auto split = rootSplit.get())
        {
            // The template part publishes the events for changes in either direction.
            if (split.IsPaneOpen() != open) split.IsPaneOpen(open);
            return;
        }

        if (open) notify_pane(L"Microsoft.UI.Xaml.Controls.NavigationView.PaneOpening");
        else if (!std::exchange(dismissing, false)) notify_closing(nullptr);
        if (generation == paneGeneration)
            notify_pane(open ? L"Microsoft.UI.Xaml.Controls.NavigationView.PaneOpened" :
                L"Microsoft.UI.Xaml.Controls.NavigationView.PaneClosed");
    }

    void NavigationView::update_settings()
    {
        bool showBack = IsBackButtonVisible() != NavigationViewBackButtonVisible::Collapsed;
        bool close = DisplayMode() == NavigationViewDisplayMode::Minimal && IsPaneOpen();
        if (applied && Template())
        {
            if (PaneDisplayMode() == NavigationViewPaneDisplayMode::Top)
            {
                Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(),
                    OverflowLabelMode() == NavigationViewOverflowLabelMode::MoreLabel ?
                        L"OverflowButtonWithLabel" : L"OverflowButtonNoLabel", false);
                if (auto area = GetTemplateChild(L"TopPaneAutoSuggestArea").try_as<Visual>())
                    area.Visibility(AutoSuggestBox() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            }
            if (auto toggle = GetTemplateChild(L"TogglePaneButton").try_as<Controls::Button>())
            {
                auto name = IsPaneOpen() ? localized_string(L"NavigationButtonOpenName", L"Close Navigation") :
                    localized_string(L"NavigationButtonClosedName", L"Open Navigation");
                auto current = Automation::AutomationProperties::GetName(toggle);
                if (current.empty() || current == paneToggleLabel) Automation::AutomationProperties::SetName(toggle, name);
                auto tip = Controls::ToolTipService::GetToolTip(toggle);
                if (!tip || (!paneToggleLabel.empty() && unbox_value_or<hstring>(tip, hstring{}) == paneToggleLabel))
                    Controls::ToolTipService::SetToolTip(toggle, box_value(name));
                paneToggleLabel = name;
            }
            if (auto button = GetTemplateChild(L"NavigationViewCloseButton").try_as<Controls::Button>())
                button.Visibility(showBack && close ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        auto value = settings.get();
        if (!value) return;
        auto state = get_self<NavigationViewTemplateSettings>(value);
        auto visible = [](bool show) { return box_value(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed); };
        auto top = PaneDisplayMode() == NavigationViewPaneDisplayMode::Top;
        auto width = CompactPaneLength();
        state->update(state->BackButtonVisibilityDescriptor, Source::Inherited, visible(showBack && !close));
        state->update(state->OpenPaneLengthDescriptor, Source::Inherited, box_value(OpenPaneLength()));
        state->update(state->PaneToggleButtonWidthDescriptor, Source::Inherited, box_value(width));
        state->update(state->SmallerPaneToggleButtonWidthDescriptor, Source::Inherited, box_value(std::max(0., width - 8)));
        state->update(state->LeftPaneVisibilityDescriptor, Source::Inherited, visible(IsPaneVisible() && !top));
        state->update(state->TopPaneVisibilityDescriptor, Source::Inherited, visible(IsPaneVisible() && top));
        state->update(state->PaneToggleButtonVisibilityDescriptor, Source::Inherited, visible(IsPaneToggleButtonVisible() && !top));
    }

    Visuals NavigationView::children()
    {
        auto result = ContentControl::children();
        for (auto const& list : { topActive ? Items{ nullptr } : menu.get(), footer.get() })
            if (list) for (auto const& item : list)
                if (auto child = item.try_as<Controls::NavigationViewItemBase>()) result.push_back(child);
        return result;
    }

    void NavigationView::update_display_mode(float width)
    {
        using Mode = NavigationViewDisplayMode;
        using Pane = NavigationViewPaneDisplayMode;
        auto previous = DisplayMode();
        auto pane = PaneDisplayMode();
        auto mode = Mode::Minimal;
        if (pane == Pane::Left) mode = Mode::Expanded;
        if (pane == Pane::LeftCompact) mode = Mode::Compact;
        if (pane == Pane::Auto)
        {
            if (width >= ExpandedModeThresholdWidth()) mode = Mode::Expanded;
            else if (width <= 0 || width >= CompactModeThresholdWidth()) mode = Mode::Compact;
        }
        if (!modeDirty && previous == mode) return;
        modeDirty = false;
        bool first = !std::exchange(initialized, true);
        update(DisplayModeDescriptor, Source::Inherited, box_value(mode));
        using Args = Controls::NavigationViewDisplayModeChangedEventArgs;
        raise<TypedEventHandler<Controls::NavigationView, Args>>(
            L"Microsoft.UI.Xaml.Controls.NavigationView.DisplayModeChanged",
            self().as<Controls::NavigationView>(), make<NavigationViewDisplayModeChangedEventArgs>(mode));
        if (modeDirty) return;
        if (Template())
        {
            using SplitMode = Controls::SplitViewDisplayMode;
            auto split = GetTemplateChild(L"RootSplitView").try_as<Controls::SplitView>();
            if (split) split.DisplayMode(mode == Mode::Expanded ? SplitMode::CompactInline :
                mode == Mode::Compact ? SplitMode::CompactOverlay : SplitMode::Overlay);
            auto name = pane == Pane::Top ? L"TopNavigationMinimal" : mode == Mode::Expanded ? L"Expanded" :
                mode == Mode::Compact ? L"Compact" : L"Minimal";
            Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), name, !first);
        }
        if (modeDirty) return;
        auto open = IsPaneOpen();
        if (mode == Mode::Expanded && IsPaneVisible() && !forceClosed) open = true;
        if (mode == Mode::Minimal || (mode == Mode::Compact && (first || previous == Mode::Expanded))) open = false;
        set_pane_for_interaction(open);
    }

    float NavigationView::item_height()
    {
        auto minimum = resource(L"NavigationViewItemOnLeftMinHeight");
        auto margin = resource(L"NavigationViewItemButtonMargin");
        auto spacing = margin ? unbox_value<Thickness>(*margin) : Thickness{ 4, 2, 4, 2 };
        return float((minimum ? unbox_value<double>(*minimum) : 36.) + spacing.Top + spacing.Bottom);
    }

    Size NavigationView::MeasureOverride(Size const& size)
    {
        mux::runtime::trace_control(*this, L"NavigationView", L"MeasureOverride");
        measure_top_navigation(size);
        Size result{};
        float contentHeight{};
        for (auto const& child : children())
        {
            child.Measure(size);
            result.Width = std::max(result.Width, child.DesiredSize().Width);
            if (child == visual.get()) contentHeight = child.DesiredSize().Height;
            else result.Height += child.DesiredSize().Height;
        }
        result.Height = std::max(result.Height, contentHeight);
        return result;
    }

    Size NavigationView::ArrangeOverride(Size const& size)
    {
        mux::runtime::trace_control(*this, L"NavigationView", L"ArrangeOverride", true);
        update_display_mode(size.Width);
        auto hidden = !IsPaneVisible() || (!IsPaneOpen() && DisplayMode() == NavigationViewDisplayMode::Minimal);
        auto width = hidden ? 0.f : std::min(size.Width, float(IsPaneOpen() ? OpenPaneLength() : CompactPaneLength()));
        auto inset = DisplayMode() == NavigationViewDisplayMode::Expanded ? width :
            std::min(width, float(CompactPaneLength()));
        auto minimum = item_height();
        float top{};
        auto items = children();
        for (auto& child : items)
        {
            if (child == visual.get())
            {
                // The template's SplitView already reserves space for its pane.
                auto left = Template() ? 0.f : inset;
                child.Arrange({ left, 0, size.Width - left, size.Height });
            }
            else
            {
                auto height = hidden ? 0.f : std::max(minimum, child.DesiredSize().Height);
                child.Arrange({ 0, top, width, height });
                top += height;
            }
        }
        return size;
    }

    Xaml::DependencyObject NavigationView::ContainerFromMenuItem(Object const& item)
    {
        if (topActive)
            for (auto const& entry : topItems)
                if (entry->model.get() == item) return entry->container.get();
        return item.try_as<Controls::NavigationViewItemBase>();
    }

    Object NavigationView::MenuItemFromContainer(Xaml::DependencyObject const& value)
    {
        return model_from_top_container(value.try_as<Controls::NavigationViewItemBase>());
    }

    Media::Animation::NavigationTransitionInfo NavigationView::recommendation(
        Object const& previous, Object const& next, bool fromOverflow)
    {
        using namespace Media::Animation;
        if (topActive && next && next != SettingsItem())
        {
            auto locate = [&](Object const& value)
            {
                return std::find_if(topItems.cbegin(), topItems.cend(),
                    [&](auto const& entry) { return entry->model.get() == value; });
            };
            auto before = locate(previous);
            auto after = locate(next);
            if (fromOverflow || (before != topItems.cend() && after != topItems.cend() && before != after))
            {
                SlideNavigationTransitionInfo transition;
                transition.Effect(fromOverflow || before < after ? SlideNavigationTransitionEffect::FromRight :
                    SlideNavigationTransitionEffect::FromLeft);
                return transition;
            }
        }
        return EntranceNavigationTransitionInfo{};
    }

    void NavigationView::replaced(Property const& key, Object const& old, Object const& next)
    {
        mux::runtime::trace_control(*this, L"NavigationView", L"OnPropertyChanged", true, key.name);
        if (&key == &TemplateDescriptor) disconnect_pane();
        ContentControl::replaced(key, old, next);
        if (&key == &IsBackButtonVisibleDescriptor || &key == &DisplayModeDescriptor ||
            &key == &OpenPaneLengthDescriptor || &key == &CompactPaneLengthDescriptor || &key == &PaneDisplayModeDescriptor ||
            &key == &IsPaneToggleButtonVisibleDescriptor || &key == &IsPaneVisibleDescriptor ||
            &key == &OverflowLabelModeDescriptor || &key == &AutoSuggestBoxDescriptor) update_settings();
        if (&key == &TemplateDescriptor) modeDirty = true;
        if (&key == &MenuItemsSourceDescriptor) watch_menu_source();
        if (&key == &MenuItemTemplateDescriptor || &key == &MenuItemTemplateSelectorDescriptor) invalidate_top_menu();
        auto sender = self().as<Controls::NavigationView>();
        if (&key == &PaneDisplayModeDescriptor)
        {
            modeDirty = true;
            if (PaneDisplayMode() != NavigationViewPaneDisplayMode::Top) disconnect_top_navigation();
            if (applied && Template()) connect_top_navigation();
            // Switching pane presenters releases focus on the outgoing item.
            if (auto owner = host())
                if (auto item = owner->focused.get(); item && item.try_as<Controls::NavigationViewItemBase>() &&
                    node(item).visual_parent() == sender) owner->focus(nullptr, Xaml::FocusState::Unfocused);
        }
        if (&key == &SelectedItemDescriptor)
        {
            if (topActive) InvalidateMeasure();
            auto generation = ++selectionGeneration;
            bool observe = control_trace_enabled(L"NavigationView");
            try
            {
                auto previousAncestors = ancestors_of(*this, old);
                auto nextAncestors = ancestors_of(*this, next);
                if (selectionGeneration != generation) return;
                if (auto before = ContainerFromMenuItem(old).try_as<Controls::NavigationViewItemBase>()) before.IsSelected(false);
                if (selectionGeneration != generation) return;
                auto container = ContainerFromMenuItem(next).try_as<Controls::NavigationViewItemBase>();
                if (container) container.IsSelected(true);
                for (auto const& parent : previousAncestors)
                {
                    if (selectionGeneration != generation) return;
                    if (std::find(nextAncestors.begin(), nextAncestors.end(), parent) == nextAncestors.end())
                        parent.IsChildSelected(false);
                }
                for (auto const& parent : nextAncestors)
                {
                    if (selectionGeneration != generation) return;
                    auto implementation = get_self<NavigationViewItem>(parent);
                    implementation->selectedDescendantOwner = make_weak(sender);
                    implementation->descendantSelectionGeneration = generation;
                    if (!parent.IsChildSelected()) parent.IsChildSelected(true);
                }
                if (selectionGeneration != generation) return;
                auto args = make_self<NavigationViewSelectionChangedEventArgs>();
                args->item.set(next);
                args->container.set(container);
                args->settings = next && next == SettingsItem();
                args->transition.set(recommendation(old, next, overflowSelection && next == *overflowSelection));
                using Arg = Controls::NavigationViewSelectionChangedEventArgs;
                using Handler = TypedEventHandler<Controls::NavigationView, Arg>;
                constexpr auto event = L"Microsoft.UI.Xaml.Controls.NavigationView.SelectionChanged";
                if (selectionRemovedFrom == this && !next) queue_event<Handler>(event, sender, args.as<Arg>());
                else raise<Handler>(event, sender, args.as<Arg>());
                if (auto item = container.try_as<Controls::NavigationViewItem>(); item && SelectedItem() == next &&
                    !NavigationViewItem::has_children(item))
                {
                    if (auto parent = get_self<NavigationViewItem>(item)->flyout_parent())
                        parent.IsExpanded(false);
                    if (IsPaneOpen() && DisplayMode() != NavigationViewDisplayMode::Expanded)
                        set_pane_for_interaction(false);
                }
            }
            catch (...)
            {
                if (observe) trace_control(*this, L"NavigationView", {}, false,
                    L"TiP NavigationViewSelectionTest: Ignored (unwound_by_exception)");
                throw;
            }
            if (observe) trace_selection(generation, old, next);
        }
        if (&key == &IsPaneOpenDescriptor) pane_changed();
    }

    void NavigationView::trace_selection(uint64_t generation, Object const& previous, Object const& next)
    {
        // Lookups may call the app's IndexOf, which can start another selection change.
        auto owned = [&](Object const& value) -> Controls::NavigationViewItemBase
        {
            if (!value) return nullptr;
            if (auto source = MenuItemsSource().try_as<Items>())
            {
                uint32_t index{};
                if (!source.IndexOf(value, index)) return nullptr;
            }
            auto item = ContainerFromMenuItem(value).try_as<Controls::NavigationViewItemBase>();
            return item && node(item).visual_parent() == self() ? item : nullptr;
        };
        std::wstring_view outcome = L"Succeeded (scenario_completed)";
        try
        {
            if (!applied) outcome = L"Ignored (not_ready)";
            else if (SelectedItem() != next) outcome = L"Failed (selected_item_mismatch)";
            else if (auto current = owned(next); current && !current.IsSelected())
                outcome = L"Failed (selected_container_not_selected)";
            else if (auto before = owned(previous); before && before != current && before.IsSelected())
                outcome = L"Failed (previous_container_still_selected)";
        }
        catch (...) { outcome = L"Ignored (unwound_by_exception)"; }
        if (selectionGeneration != generation) outcome = L"Ignored (superseded)";
        std::wstring message = L"TiP NavigationViewSelectionTest: ";
        trace_control(*this, L"NavigationView", {}, false, message.append(outcome));
    }

    void NavigationView::select(Object const& value, bool invoked)
    {
        mux::runtime::trace_control(*this, L"NavigationView", L"OnSelectionChanged");
        auto container = ContainerFromMenuItem(value).try_as<Controls::NavigationViewItemBase>();
        auto item = container.try_as<Controls::NavigationViewItem>();
        auto canSelect = !item || !invoked || item.SelectsOnInvoked();
        auto fromOverflow = invoked && canSelect && item && get_self<NavigationViewItem>(item)->inTopOverflow;
        if (invoked)
        {
            auto args = make_self<NavigationViewItemInvokedEventArgs>();
            args->item.set(item && item == value ? item.Content() : value);
            args->container.set(container);
            args->settings = value && value == SettingsItem();
            args->transition.set(recommendation(canSelect ? SelectedItem() : nullptr, value, fromOverflow));
            using Arg = Controls::NavigationViewItemInvokedEventArgs;
            raise<TypedEventHandler<Controls::NavigationView, Arg>>(
                L"Microsoft.UI.Xaml.Controls.NavigationView.ItemInvoked", self().as<Controls::NavigationView>(), args.as<Arg>());
        }
        if (!item || !invoked || item.SelectsOnInvoked())
        {
            struct Restore
            {
                Object const*& marker;
                Object const* value;
                ~Restore() { marker = value; }
            } restore{ overflowSelection, std::exchange(overflowSelection, fromOverflow ? &value : nullptr) };
            SelectedItem(value);
        }
    }

    void NavigationView::invoke_item(Object const& value)
    {
        auto input = value.try_as<Controls::NavigationViewItemBase>();
        select(input ? model_from_top_container(input) : value, true);
        if (auto item = value.try_as<Controls::NavigationViewItem>())
        {
            if (NavigationViewItem::has_children(item)) item.IsExpanded(!item.IsExpanded());
            else
            {
                if (get_self<NavigationViewItem>(item)->inTopOverflow)
                    if (auto button = overflowButton.get(); button && button.Flyout()) button.Flyout().Hide();
                if (IsPaneOpen() && DisplayMode() != NavigationViewDisplayMode::Expanded) set_pane_for_interaction(false);
            }
        }
    }

    void NavigationView::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        if (SelectionFollowsFocus() != NavigationViewSelectionFollowsFocus::Enabled) return;
        auto item = args.OriginalSource().try_as<Controls::NavigationViewItem>();
        if (item && item.SelectsOnInvoked() && !item.IsSelected() && get_self<NavigationViewItem>(item)->navigation_view() == self())
            select(model_from_top_container(item), true);
    }

    void NavigationView::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        mux::runtime::trace_control(*this, L"NavigationView", L"OnKeyDown");
        if (e.Handled()) return;
        auto key = e.Key();
        if (key == Key::GamepadView && !IsPaneOpen() && PaneDisplayMode() != NavigationViewPaneDisplayMode::Top)
        {
            IsPaneOpen(true);
            e.Handled(true);
            return;
        }
        if (key == Key::GoBack || key == Key::XButton1 || (key == Key::Left && e.KeyStatus().IsMenuKeyDown))
        {
            e.Handled(try_dismiss());
            return;
        }
        if (key == Key::Escape || e.OriginalKey() == Key::GamepadB)
        {
            auto split = rootSplit.get();
            if (split ? get_self<SplitView>(split)->can_dismiss() :
                IsPaneOpen() && DisplayMode() != NavigationViewDisplayMode::Expanded)
            {
                e.Handled(true);
                try_dismiss();
            }
            return;
        }
        auto item = e.OriginalSource().try_as<Controls::NavigationViewItem>();
        bool activate = key == Key::Enter || key == Key::Space || e.OriginalKey() == Key::GamepadA;
        if (activate && (e.KeyStatus().WasKeyDown || (key == Key::Space && e.KeyStatus().IsMenuKeyDown))) return;
        if (item && activate && get_self<NavigationViewItem>(item)->navigation_view() == self())
        {
            e.Handled(true);
            invoke_item(item);
            return;
        }
        auto list = MenuItems();
        uint32_t index{};
        if (item)
        {
            if (!list.IndexOf(item, index))
            {
                list = FooterMenuItems();
                if (!list.IndexOf(item, index)) return;
            }
        }
        else
        {
            if (e.OriginalSource() != self() || !list.Size()) return;
            if (!list.IndexOf(SelectedItem(), index)) index = 0;
        }

        if (activate)
        {
            e.Handled(true);
            invoke_item(list.GetAt(index));
            return;
        }

        if (key != Key::Down && key != Key::Up && key != Key::Home && key != Key::End) return;
        int step = key == Key::Down || key == Key::Home ? 1 : -1;
        int64_t start = key == Key::Home ? 0 : key == Key::End ? int64_t(list.Size()) - 1 : int64_t(index) + step;
        for (auto i = start; i >= 0 && i < list.Size(); i += step)
        {
            auto next = list.GetAt(uint32_t(i)).try_as<Controls::NavigationViewItem>();
            if (!next || !next.IsTabStop()) continue;
            if (next.Focus(Xaml::FocusState::Keyboard))
            {
                e.Handled(true);
                break;
            }
        }
    }

    void NavigationView::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (e.Handled()) return;
        bool chevron{};
        for (auto child = e.OriginalSource().try_as<Visual>(); child && child != self(); child = node(child).visual_parent())
        {
            if (auto element = child.try_as<Element>(); element && element.Name() == L"ExpandCollapseChevron") chevron = true;
            if (auto item = child.try_as<Controls::NavigationViewItemBase>())
            {
                if (auto group = item.try_as<Controls::NavigationViewItem>(); chevron && NavigationViewItem::has_children(group))
                    group.IsExpanded(!group.IsExpanded());
                else invoke_item(item);
                e.Handled(true);
                return;
            }
        }
        if (!rootSplit.get() && IsPaneOpen() && DisplayMode() != NavigationViewDisplayMode::Expanded &&
            e.GetCurrentPoint(self()).Position().X >= OpenPaneLength())
        {
            e.Handled(true);
            try_dismiss();
        }
    }

#define WINUI_XAML_NAVIGATIONVIEW_4
#include "xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItem.cpp"
#undef WINUI_XAML_NAVIGATIONVIEW_4

    void NavigationView::CoerceToGreaterThanZero(double& value) { value = std::max(value, 0.0); }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_NAVIGATIONVIEW
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/NavigationViewItemPresenter/NavigationViewItemPresenter.cpp"
#undef WINUI_XAML_NAVIGATIONVIEW
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct Selection : implements<Selection, Automation::Provider::ISelectionProvider>
    {
        explicit Selection(Controls::NavigationView const& view) : owner(view) {}
        bool CanSelectMultiple() { return false; }
        bool IsSelectionRequired() { return false; }
        com_array<Automation::Provider::IRawElementProviderSimple> GetSelection()
        {
            auto view = owner.get();
            if (!view) throw hresult_error(HRESULT(0x80040201));
            auto item = view.SelectedItem().try_as<Xaml::UIElement>();
            if (!item) return {};
            auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(item);
            if (!peer) return {};
            return { get_self<AutomationPeer>(peer)->ProviderFromPeer(peer) };
        }
        weak_ref<Controls::NavigationView> owner;
    };

    struct SelectionItem : implements<SelectionItem, Automation::Provider::ISelectionItemProvider>
    {
        explicit SelectionItem(Controls::NavigationViewItem const& item) : owner(item) {}
        auto target()
        {
            auto item = owner.get();
            auto view = item ? get_self<Controls::implementation::NavigationViewItem>(item)->navigation_view() : nullptr;
            if (!view) throw hresult_error(HRESULT(0x80040201));
            return std::pair{ view, item };
        }
        bool IsSelected() { return target().second.IsSelected(); }
        Automation::Provider::IRawElementProviderSimple SelectionContainer()
        {
            auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(target().first);
            return get_self<AutomationPeer>(peer)->ProviderFromPeer(peer);
        }
        void Select()
        {
            auto [view, item] = target();
            if (!view.IsEnabled() || !item.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            // Selecting from UIA goes through the same invocation path as a click.
            get_self<Controls::implementation::NavigationView>(view)->select(item, true);
        }
        void AddToSelection() { Select(); }
        void RemoveFromSelection()
        {
            auto [view, item] = target();
            if (view.SelectedItem() == item) view.SelectedItem(nullptr);
        }
        weak_ref<Controls::NavigationViewItem> owner;
    };

#define WINUI_XAML_NAVIGATIONVIEW
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/NavigationViewAutomationPeer/NavigationViewAutomationPeer.cpp"
#undef WINUI_XAML_NAVIGATIONVIEW

#define WINUI_XAML_NAVIGATIONVIEW
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/NavigationViewItemAutomationPeer/NavigationViewItemAutomationPeer.cpp"
#undef WINUI_XAML_NAVIGATIONVIEW
}

#endif
