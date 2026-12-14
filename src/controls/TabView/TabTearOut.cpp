// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/TabView/TabView.mux.h"
#include "controls/TabViewTabTearOutWindowRequestedEventArgs/TabViewTabTearOutWindowRequestedEventArgs.mux.h"
#include "controls/TabViewTabTearOutRequestedEventArgs/TabViewTabTearOutRequestedEventArgs.mux.h"
#include "controls/TabViewExternalTornOutTabsDroppingEventArgs/TabViewExternalTornOutTabsDroppingEventArgs.mux.h"
#include "controls/TabViewExternalTornOutTabsDroppedEventArgs/TabViewExternalTornOutTabsDroppedEventArgs.mux.h"
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Windowing.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Window = UI::Windowing::AppWindow;
        using Region = UI::Input::NonClientRegionKind;
        // XAML objects are thread-affine. Only a tab strip on this dispatcher
        // can synchronously accept a tab during the native move-size loop.
        thread_local std::vector<weak_ref<Controls::TabView>> targets;

        bool contains(TabView::Rect const& rect, TabView::Point const& point, float margin = 0)
        {
            return point.X >= rect.X - margin && point.Y >= rect.Y - margin &&
                point.X < rect.X + rect.Width + margin && point.Y < rect.Y + rect.Height + margin;
        }

        void caption_region(TabView::PointerSource const& source, std::optional<TabView::ScreenRect> previous,
            std::optional<TabView::ScreenRect> next)
        {
            auto regions = source.GetRegionRects(Region::Caption);
            std::vector<TabView::ScreenRect> updated(regions.begin(), regions.end());
            if (previous)
            {
                auto old = std::find(updated.begin(), updated.end(), *previous);
                if (old != updated.end()) updated.erase(old);
            }
            if (next) updated.push_back(*next);
            source.SetRegionRects(Region::Caption, updated);
        }
    }

    UI::WindowId TabView::window_id()
    {
        if (auto root = XamlRoot())
            if (auto environment = root.ContentIslandEnvironment()) return environment.AppWindowId();
        return {};
    }

    TabView::Rect TabView::bounds(Element const& element)
    {
        return element.TransformToVisual(nullptr).TransformBounds(
            { 0, 0, float(element.ActualWidth()), float(element.ActualHeight()) });
    }

    void TabView::detach_window()
    {
        if (auto source = std::exchange(pointerSource, nullptr))
        {
            source.EnteringMoveSize(enterToken);
            source.EnteredMoveSize(enteredToken);
            source.WindowRectChanging(moveToken);
            source.ExitedMoveSize(exitToken);
            registered = {};
            if (auto old = std::exchange(caption, std::nullopt)) caption_region(source, old, std::nullopt);
        }
    }

    void TabView::watch_window(bool enable)
    {
        auto id = enable ? window_id() : UI::WindowId{};
        auto instance = self().as<View>();
        std::erase_if(targets, [&](auto const& entry)
        {
            auto target = entry.get();
            return !target || target == instance;
        });
        if (id.Value != registered.Value || !enable) detach_window();
        if (!enable || !id.Value) return;
        targets.emplace_back(instance);
        if (!pointerSource)
        {
            pointerSource = PointerSource::GetForWindowId(id);
            if (!pointerSource) return;
            registered = id;
            enterToken = pointerSource.EnteringMoveSize([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->entering(args);
            });
            enteredToken = pointerSource.EnteredMoveSize([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get(); owner && owner->phase == Move::Starting)
                    owner->phase = owner->TabItems().Size() > 1 ? Move::Within : Move::TornOut;
            });
            moveToken = pointerSource.WindowRectChanging([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->moving(args);
            });
            exitToken = pointerSource.ExitedMoveSize([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->exited();
            });
        }
        update_region();
    }

    void TabView::update_region()
    {
        if (!IsLoaded() || !CanTearOutTabs()) return;
        if (window_id().Value != registered.Value) { watch_window(true); return; }
        auto view = strip.get();
        if (!pointerSource || !view || !view.IsLoaded()) return;
        auto converter = XamlRoot().CoordinateConverter();
        if (!converter) return;
        auto rect = bounds(view);
        if (rect.X < 0 || rect.Y < 0) return;
        auto window = UI::Content::ContentCoordinateConverter::CreateForWindowId(registered);
        auto local = window.ConvertScreenToLocal(converter.ConvertLocalToScreen(rect));
        ScreenRect area{ int32_t(local.X), int32_t(local.Y), int32_t(local.Width), int32_t(local.Height) };
        if (caption && *caption == area) return;
        caption_region(pointerSource, caption, area);
        caption = area;
    }

    TabView::Tab TabView::hit_tab(Point const& point)
    {
        auto view = strip.get();
        if (!view || !contains(bounds(view), point)) return nullptr;
        for (int32_t i = 0; i < int32_t(view.Items().Size()); ++i)
            if (auto tab = tab_at(i); tab && enabled_at(i) && contains(bounds(tab), point)) return tab;
        return nullptr;
    }

    void TabView::entering(UI::Input::EnteringMoveSizeEventArgs const& args)
    {
        if (args.MoveSizeOperation() != UI::Input::MoveSizeOperation::Move || phase != Move::Idle) return;
        auto root = XamlRoot();
        if (!root || !root.CoordinateConverter()) return;
        auto tab = hit_tab(root.CoordinateConverter().ConvertScreenToLocal(args.PointerScreenPoint()));
        if (!tab) return;
        auto item = strip.get().ItemFromContainer(tab);
        auto location = bounds(tab);
        origin = { location.X, location.Y };
        offset = {};
        SelectedItem(item);
        auto id = registered;
        if (TabItems().Size() > 1)
        {
            auto request = make_self<TabViewTabTearOutWindowRequestedEventArgs>(item, tab);
            notify(L"Microsoft.UI.Xaml.Controls.TabView.TabTearOutWindowRequested",
                request.as<Controls::TabViewTabTearOutWindowRequestedEventArgs>());
            id = request->NewWindowId();
            if (!id.Value || id.Value == registered.Value) return;
            auto next = UI::GetWindowFromWindowId(id);
            auto current = UI::GetWindowFromWindowId(registered);
            WINDOWPLACEMENT placement{};
            placement.length = sizeof(placement);
            RECT rect{};
            if (!next || !current || !GetWindowPlacement(current, &placement) || !GetWindowRect(current, &rect)) return;
            args.MoveSizeWindowId(id);
            auto normal = placement.rcNormalPosition;
            SetWindowPos(next, current, rect.left, rect.top, normal.right - normal.left, normal.bottom - normal.top,
                SWP_SHOWWINDOW | SWP_NOACTIVATE);
            // The move loop requires a visible target when it starts.
            if (auto queue = DispatcherQueue())
                queue.TryEnqueue([weak = get_weak(), id]
                {
                    if (auto owner = weak.get(); owner && owner->movingWindow.Value == id.Value &&
                        (owner->phase == Move::Within || owner->phase == Move::Starting))
                        if (auto window = Window::GetFromWindowId(id)) window.Hide();
                });
        }
        movingWindow = id;
        movingTab.set(tab);
        movingItem.set(item);
        containing = self().as<View>();
        phase = Move::Starting;
    }

    void TabView::moving(UI::Input::WindowRectChangingEventArgs const& args)
    {
        if (phase == Move::Within)
        {
            auto view = containing.get();
            if (!view || !view.XamlRoot()) return;
            auto owner = get_self<TabView>(view);
            auto strip = owner->strip.get();
            auto current = owner->tab_for(movingItem.get());
            if (!current || !strip) return;
            auto point = view.XamlRoot().CoordinateConverter().ConvertScreenToLocal(args.PointerScreenPoint());
            if (contains(bounds(strip), point, 1))
            {
                if (auto tab = owner->hit_tab(point); tab && tab != current)
                    owner->move_to(current, strip.IndexFromContainer(tab));
            }
            else tear_out(current);
        }
        else if (phase == Move::TornOut) merge(args.PointerScreenPoint());
        else return;
        if (auto root = XamlRoot())
        {
            auto rect = args.NewWindowRect();
            rect.X -= int32_t(offset.X * root.RasterizationScale());
            rect.Y -= int32_t(offset.Y * root.RasterizationScale());
            args.NewWindowRect(rect);
        }
    }

    void TabView::tear_out(Tab const& tab)
    {
        auto view = containing.get();
        if (!view) return;
        auto item = movingItem.get();
        get_self<TabView>(view)->notify(L"Microsoft.UI.Xaml.Controls.TabView.TabTearOutRequested",
            make_self<TabViewTabTearOutRequestedEventArgs>(item, tab, movingWindow)
                .as<Controls::TabViewTabTearOutRequestedEventArgs>());
        phase = Move::TornOut;
        containing = nullptr;
        if (auto window = Window::GetFromWindowId(movingWindow)) window.Show();
        auto candidates = targets;
        for (auto const& entry : candidates)
        {
            auto target = entry.get();
            if (!target || get_self<TabView>(target)->window_id().Value != movingWindow.Value) continue;
            uint32_t index{};
            if (!target.TabItems().IndexOf(item, index)) continue;
            containing = target;
            target.UpdateLayout();
            if (auto row = target.ContainerFromIndex(int32_t(index)).try_as<Tab>())
            {
                auto position = bounds(row);
                offset = { position.X - origin.X, position.Y - origin.Y };
            }
            break;
        }
    }

    int32_t TabView::insertion(ScreenPoint const& screen)
    {
        auto root = XamlRoot();
        auto list = strip.get();
        if (!root || !list || !root.CoordinateConverter()) return -1;
        auto point = root.CoordinateConverter().ConvertScreenToLocal(screen);
        auto button = add.get();
        if (!contains(bounds(list), point) && !(button && IsAddTabButtonVisible() && contains(bounds(button), point))) return -1;
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        int32_t count = int32_t(list.Items().Size());
        for (int32_t index = 0; index < count; ++index)
        {
            auto row = tab_at(index);
            if (!row) continue;
            auto rect = bounds(row);
            if ((point.X < rect.X + rect.Width / 2) != rtl) return index;
        }
        return count;
    }

    void TabView::merge(ScreenPoint const& screen)
    {
        auto tab = movingTab.get();
        auto item = movingItem.get();
        auto candidates = targets;
        for (auto const& entry : candidates)
        {
            auto target = entry.get();
            if (!target || target == containing.get() || !target.IsLoaded() || !target.CanTearOutTabs()) continue;
            auto other = get_self<TabView>(target);
            if (other->window_id().Value == movingWindow.Value) continue;
            auto index = other->insertion(screen);
            if (index < 0) continue;
            auto args = make_self<TabViewExternalTornOutTabsDroppingEventArgs>(item, tab, index);
            other->notify(L"Microsoft.UI.Xaml.Controls.TabView.ExternalTornOutTabsDropping",
                args.as<Controls::TabViewExternalTornOutTabsDroppingEventArgs>());
            if (!args->AllowDrop()) continue;
            other->notify(L"Microsoft.UI.Xaml.Controls.TabView.ExternalTornOutTabsDropped",
                make_self<TabViewExternalTornOutTabsDroppedEventArgs>(item, tab, index)
                    .as<Controls::TabViewExternalTornOutTabsDroppedEventArgs>());
            target.SelectedItem(item);
            if (auto next = Window::GetFromWindowId(other->window_id())) next.MoveInZOrderAtTop();
            containing = target;
            phase = Move::Within;
            offset = {};
            if (auto window = Window::GetFromWindowId(movingWindow)) window.Hide();
            break;
        }
    }

    void TabView::exited()
    {
        if (phase == Move::Idle) return;
        auto id = movingWindow;
        auto current = containing.get();
        phase = Move::Idle;
        movingWindow = {};
        movingItem.set(nullptr);
        movingTab.set(nullptr);
        containing = nullptr;
        if (auto window = Window::GetFromWindowId(id); window && !window.IsVisible())
        {
            std::erase_if(targets, [&](auto const& weak)
            {
                auto view = weak.get();
                return !view || get_self<TabView>(view)->window_id().Value == id.Value;
            });
            if (auto hwnd = UI::GetWindowFromWindowId(id)) PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }
        else if (current) get_self<TabView>(current)->update_region();
        update_region();
        update_widths();
    }
}
