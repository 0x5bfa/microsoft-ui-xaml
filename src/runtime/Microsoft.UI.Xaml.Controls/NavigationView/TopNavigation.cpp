// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/NavigationView/NavigationView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/NavigationViewItem/NavigationViewItem.mux.h"
#include "Controls.NavigationViewTemplateSettings.mux.g.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include <numeric>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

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
}
