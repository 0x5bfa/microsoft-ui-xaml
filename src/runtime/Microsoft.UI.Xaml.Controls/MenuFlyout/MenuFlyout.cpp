// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SplitMenuFlyoutItem/SplitMenuFlyoutItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyoutPresenter/MenuFlyoutPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyoutItem/MenuFlyoutItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyoutSubItem/MenuFlyoutSubItem.mux.h"
#include "Controls.Primitives.MenuFlyoutPresenterTemplateSettings.mux.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/MenuFlyoutPresenterAutomationPeer/MenuFlyoutPresenterAutomationPeer.mux.h"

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

    Object MenuFlyoutPresenter::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        if (&key == &TemplateSettingsDescriptor)
        {
            auto settings = make<Primitives::implementation::MenuFlyoutPresenterTemplateSettings>();
            initialize(key, settings);
            return settings;
        }
        return ItemsControl::initial(key);
    }

    MenuFlyoutPresenter::Visual MenuFlyoutPresenter::default_content()
    {
        using Color = winrt::Windows::UI::Color;
        Media::Brush background{ nullptr };
        if (auto value = resource(L"MenuFlyoutPresenterBackground")) background = value->try_as<Media::Brush>();
        if (!background)
            background = Media::SolidColorBrush(ActualTheme() == Xaml::ElementTheme::Dark ?
                Color{ 255, 32, 32, 32 } : Color{ 255, 255, 255, 255 });
        update(BackgroundDescriptor, Source::Inherited, background);
        Controls::ScrollViewer viewer;
        viewer.Name(L"MenuFlyoutPresenterScrollViewer");
        viewer.IsTabStop(false);
        viewer.HorizontalScrollMode(Controls::ScrollMode::Disabled);
        viewer.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Auto);
        viewer.Content(ItemsControl::default_content());
        scroller = viewer;
        get_self<Xaml::implementation::FrameworkElement>(viewer.as<Element>())->scopeRoot = true;
        return viewer;
    }

    void MenuFlyoutPresenter::OnApplyTemplate()
    {
        scroller = {};
        if (auto scroll = GetTemplateChild(L"MenuFlyoutPresenterScrollViewer").try_as<Controls::ScrollViewer>())
        {
            scroller = scroll;
            scroll.IsTabStop(false);
            if (Template() && (!ItemsPanelRoot() || scroll.Content() != ItemsPanelRoot()))
                scroll.Content(ItemsControl::default_content());
            // Attach the item panel before the host computes the initial tab stops.
            scroll.ApplyTemplate();
        }
        refresh_columns();
    }

    void MenuFlyoutPresenter::OnItemsChanged(Object const&)
    {
        refresh_columns();
    }

    void MenuFlyoutPresenter::refresh_columns()
    {
        checks = icons = shortcuts = false;
        for (auto const& entry : Items())
        {
            auto item = entry.try_as<Controls::MenuFlyoutItemBase>();
            if (!item || item.Visibility() == Xaml::Visibility::Collapsed) continue;
            auto value = get_self<MenuFlyoutItemBase>(item);
            checks |= value->check_state().has_value();
            icons |= value->has_icon();
            if (auto command = entry.try_as<Controls::MenuFlyoutItem>())
                shortcuts |= !command.KeyboardAcceleratorTextOverride().empty();
        }
        for (auto const& entry : Items())
            if (auto item = entry.try_as<Controls::MenuFlyoutItemBase>())
                get_self<MenuFlyoutItemBase>(item)->update_state(false);
        InvalidateMeasure();
    }

    MenuFlyoutPresenter::Size MenuFlyoutPresenter::MeasureOverride(Size const& available)
    {
        auto width = touch ? 240.0 : 96.0;
        if (auto value = resource(touch ? L"FlyoutThemeTouchMinWidth" : L"FlyoutThemeMinWidth"))
            width = unbox_value_or<double>(*value, width);
        width = std::min(width, double(available.Width));
        auto settings = get_self<Primitives::implementation::MenuFlyoutPresenterTemplateSettings>(TemplateSettings());
        settings->update(settings->FlyoutContentMinWidthDescriptor, Source::Inherited, box_value(width));
        double maxWidth{};
        std::vector<Controls::MenuFlyoutItem> itemsWithText;
        for (auto const& entry : Items())
        {
            if (auto item = entry.try_as<Controls::MenuFlyoutItem>(); item && item.Visibility() == Xaml::Visibility::Visible)
            {
                itemsWithText.push_back(item);
                if (shortcuts) maxWidth = std::max(maxWidth, get_self<MenuFlyoutItem>(item)->accelerator_width());
            }
        }
        for (auto const& item : itemsWithText) get_self<MenuFlyoutItem>(item)->accelerator_width(maxWidth);
        auto result = ItemsControl::MeasureOverride(available);
        if (!Template()) result.Width = std::max(result.Width, float(width));
        return result;
    }

    void MenuFlyoutPresenter::arrange_core(Rect const& rect)
    {
        auto placement = rect;
        if (auto flyout = menu.get(); point && flyout && flyout.Target() && XamlRoot())
        {
            auto origin = flyout.Target().TransformToVisual(nullptr).TransformPoint(*point);
            auto bounds = XamlRoot().Size();
            if (FlowDirection() == Xaml::FlowDirection::RightToLeft) origin.X -= rect.Width;
            if (origin.Y + rect.Height > bounds.Height) origin.Y -= rect.Height;
            placement.X = std::clamp(origin.X, 0.f, std::max(0.f, bounds.Width - rect.Width));
            placement.Y = std::clamp(origin.Y, 0.f, std::max(0.f, bounds.Height - rect.Height));
        }
        ItemsControl::arrange_core(placement);
    }

    bool MenuFlyoutPresenter::close_split()
    {
        if (auto split = activeSplit.get())
        {
            // A sibling now owns focus. Don't restore it to the secondary button.
            activeSplit = {};
            auto item = get_self<SplitMenuFlyoutItem>(split);
            item->collapse();
            if (item->expanded())
            {
                activeSplit = split;
                return false;
            }
        }
        return true;
    }

    void MenuFlyoutPresenter::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        ItemsControl::OnGotFocus(args);
        if (auto split = activeSplit.get())
        {
            auto source = args.OriginalSource().try_as<Visual>();
            while (source && source != split && source != self()) source = node(source).visual_parent();
            if (source == self()) close_split();
        }
    }

    bool MenuFlyoutPresenter::move_focus(int step, bool edge)
    {
        auto list = Items();
        auto count = int(list.Size());
        int index = step > 0 ? -1 : count;
        uint32_t focusedIndex{};
        if (!edge && host())
        {
            auto focused = host()->focused.get();
            while (focused && focused != self() && !focused.try_as<Controls::MenuFlyoutItemBase>())
                focused = node(focused).visual_parent();
            if (focused && list.IndexOf(focused, focusedIndex)) index = int(focusedIndex);
        }
        for (int remaining = count; remaining; --remaining)
        {
            index = (index + step + count) % count;
            auto item = list.GetAt(uint32_t(index)).try_as<Controls::MenuFlyoutItemBase>();
            if (!item || !item.IsTabStop() || !item.IsEnabled() || item.Visibility() != Xaml::Visibility::Visible) continue;
            auto split = item.try_as<Controls::SplitMenuFlyoutItem>();
            if (!(split && get_self<SplitMenuFlyoutItem>(split)->focus_part(step < 0, Xaml::FocusState::Keyboard)) &&
                !item.Focus(Xaml::FocusState::Keyboard)) continue;
            if (auto scroll = scroller.get(); scroll && item.XamlRoot() && item.XamlRoot() == scroll.XamlRoot())
            {
                auto top = item.TransformToVisual(scroll).TransformPoint({}).Y;
                auto bottom = top + item.ActualHeight();
                if (top < 0) scroll.ChangeView(nullptr, scroll.VerticalOffset() + top, nullptr, true);
                else if (bottom > scroll.ViewportHeight())
                    scroll.ChangeView(nullptr, scroll.VerticalOffset() + bottom - scroll.ViewportHeight(), nullptr, true);
            }
            return true;
        }
        return false;
    }

    void MenuFlyoutPresenter::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        auto key = args.Key();
        if (key == Key::Up || key == Key::GamepadDPadUp || key == Key::GamepadLeftThumbstickUp || key == Key::End)
            args.Handled(move_focus(-1, key == Key::End));
        else if (key == Key::Down || key == Key::GamepadDPadDown || key == Key::GamepadLeftThumbstickDown || key == Key::Home)
            args.Handled(move_focus(1, key == Key::Home));
        else if (auto flyout = menu.get())
        {
            bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
            bool back = key == (rtl ? Key::Right : Key::Left) || key == (rtl ? Key::GamepadDPadRight : Key::GamepadDPadLeft);
            if ((back && get_self<MenuFlyout>(flyout)->parentMenu.get()) || key == Key::GamepadB || key == Key::Escape)
            {
                args.Handled(true);
                flyout.Hide();
            }
        }
    }

    MenuFlyoutPresenter::Peer MenuFlyoutPresenter::OnCreateAutomationPeer()
    {
        return Automation::Peers::MenuFlyoutPresenterAutomationPeer(self().as<Controls::MenuFlyoutPresenter>());
    }
}
