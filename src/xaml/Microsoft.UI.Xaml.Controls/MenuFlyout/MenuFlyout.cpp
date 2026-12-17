// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/SplitMenuFlyoutItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyout.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutSubItem.h"
#include "Controls.Primitives.MenuFlyoutPresenterTemplateSettings.mux.g.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/MenuFlyoutPresenterAutomationPeer/MenuFlyoutPresenterAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using Events = Automation::Peers::AutomationEvents;

    MenuFlyout::List MenuFlyout::Items()
    {
        if (!items.get())
        {
            auto list = make_self<ObjectVector<Controls::MenuFlyoutItemBase>>();
            list->validate = [](auto const&, auto const& next)
            {
                std::set<Controls::MenuFlyoutItemBase> unique;
                for (auto const& item : next)
                    if (!item || !unique.insert(item).second) throw hresult_invalid_argument();
            };
            list->changed = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                    if (auto view = owner->current.get()) owner->refresh(view);
            };
            items.set(list.as<List>());
        }
        return items.get();
    }

    void MenuFlyout::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        tracking.check_thread();
        if (!args) throw hresult_invalid_argument();
        for (auto const& item : Items())
        {
            if (args.Handled()) break;
            if (item.IsEnabled() && item.Visibility() == Xaml::Visibility::Visible)
                item.TryInvokeKeyboardAccelerator(args);
        }
    }

    void MenuFlyout::refresh(Controls::MenuFlyoutPresenter const& view)
    {
        // ItemsControl consumes an IIterable<IInspectable>. Keep the snapshot
        // in the tracker graph and release it when the presenter is detached.
        std::vector<Object> values;
        for (auto const& item : Items()) values.push_back(item);
        auto snapshot = make<ObjectVector<Object>>();
        snapshot.ReplaceAll(values);
        view.ItemsSource(snapshot);
    }

    void MenuFlyout::ShowAt(Xaml::UIElement const& target, Point const& position)
    {
        if (!target || !std::isfinite(position.X) || !std::isfinite(position.Y)) throw hresult_invalid_argument();
        if (IsOpen()) return;
        auto anchor = target.try_as<Xaml::FrameworkElement>();
        for (auto parent = target; !anchor && parent;)
        {
            parent = Xaml::implementation::UIElement::node(parent).visual_parent();
            anchor = parent.try_as<Xaml::FrameworkElement>();
        }
        if (!anchor) throw hresult_invalid_argument();
        auto previous = std::exchange(point, target.TransformToVisual(anchor).TransformPoint(position));
        struct Reset { std::optional<Point>& value; std::optional<Point> old; ~Reset() { value = old; } } reset{ point, previous };
        FlyoutBase::ShowAt(anchor);
    }

    Controls::Control MenuFlyout::CreatePresenter()
    {
        Controls::MenuFlyoutPresenter view;
        auto state = get_self<MenuFlyoutPresenter>(view);
        state->menu = get_strong().as<Controls::MenuFlyout>();
        state->point = point;
        if (auto target = Target())
        {
            view.FlowDirection(target.FlowDirection());
            view.DataContext(target.DataContext());
            view.RequestedTheme(target.ActualTheme());
            if (auto surface = Xaml::implementation::UIElement::node(target).host())
                for (auto const& [id, pointer] : surface->pointers)
                    if (pointer && pointer->pointer && pointer->pointer.PointerDeviceType() == UI::Input::PointerDeviceType::Touch)
                        state->touch = true;
        }
        if (auto style = MenuFlyoutPresenterStyle()) view.Style(style);
        if (auto backdrop = SystemBackdrop()) view.SystemBackdrop(backdrop);
        current = view;
        refresh(view);
        // FlyoutBase enters the tab sequence immediately after connecting the presenter.
        view.ApplyTemplate();
        return view;
    }

    void MenuFlyout::replaced(Property const& key, Object const& old, Object const& next)
    {
        FlyoutBase::replaced(key, old, next);
        if (auto view = current.get())
        {
            if (&key == &MenuFlyoutPresenterStyleDescriptor) view.Style(MenuFlyoutPresenterStyle());
            if (&key == &SystemBackdropDescriptor) view.SystemBackdrop(SystemBackdrop());
            if (&key == &IsOpenDescriptor && Automation::Peers::AutomationPeer::ListenerExists(
                IsOpen() ? Events::MenuOpened : Events::MenuClosed))
                if (auto peer = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(view))
                    peer.RaiseAutomationEvent(IsOpen() ? Events::MenuOpened : Events::MenuClosed);
        }
    }

    void MenuFlyout::dismissed()
    {
        auto view = current.get();
        current = {};
        if (view)
        {
            auto presenter = get_self<MenuFlyoutPresenter>(view);
            presenter->close_split();
            if (auto child = presenter->expanded.get()) get_self<MenuFlyoutSubItem>(child)->collapse();
            view.ItemsSource(nullptr);
        }
    }

    void MenuFlyout::close_chain()
    {
        auto parent = parentMenu.get();
        Hide();
        if (!IsOpen() && parent && parent.IsOpen()) get_self<MenuFlyout>(parent)->close_chain();
    }

#define WINUI_XAML_MENUFLYOUT
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutPresenter.cpp"
#undef WINUI_XAML_MENUFLYOUT
}
