// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_MENUFLYOUTPEERS)
    MenuFlyoutSubItem::Peer MenuFlyoutSubItem::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::MenuFlyoutSubItemAutomationPeer>(
            self().as<Controls::MenuFlyoutSubItem>()).as<Peer>();
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyout.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutSubItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RadioMenuFlyoutItem/RadioMenuFlyoutItem.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    Controls::MenuFlyout MenuFlyoutSubItem::ensure_menu()
    {
        if (auto value = submenu.get()) return value;
        Controls::MenuFlyout value;
        auto changed = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto item = weak.get())
            {
                bool open = item->expanded();
                if (!open)
                {
                    if (auto view = item->parent_presenter())
                    {
                        auto& expanded = get_self<MenuFlyoutPresenter>(view)->expanded;
                        if (expanded.get() == item->self()) expanded = {};
                    }
                    item->submenu.get().OverlayInputPassThroughElement(nullptr);
                }
                item->update_state(true);
                if (Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
                    if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(item->self()))
                        current.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(),
                            box_value(int32_t(!open)), box_value(int32_t(open)));
            }
        };
        value.Opened(changed);
        value.Closed(changed);
        submenu.set(value);
        return value;
    }

    MenuFlyoutSubItem::List MenuFlyoutSubItem::Items() { return ensure_menu().Items(); }

    void MenuFlyoutSubItem::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        MenuFlyoutItemBase::OnProcessKeyboardAccelerators(args);
        if (!args.Handled() && submenu.get()) submenu.get().TryInvokeKeyboardAccelerator(args);
    }

    bool MenuFlyoutSubItem::expanded()
    {
        auto value = submenu.get();
        return value && value.IsOpen();
    }

    void MenuFlyoutSubItem::collapse()
    {
        if (timer) timer.Stop();
        if (auto value = submenu.get()) value.Hide();
    }

    void MenuFlyoutSubItem::invoke()
    {
        if (timer) timer.Stop();
        if (!enabled() || expanded() || !Items().Size()) return;
        auto view = parent_presenter();
        auto value = ensure_menu();
        if (view)
        {
            auto parent = get_self<MenuFlyoutPresenter>(view);
            if (!parent->close_split()) return;
            if (auto other = parent->expanded.get(); other && other != self())
            {
                get_self<MenuFlyoutSubItem>(other)->collapse();
                if (get_self<MenuFlyoutSubItem>(other)->expanded()) return;
            }
            auto menu = parent->menu.get();
            get_self<MenuFlyout>(value)->parentMenu = menu;
            value.MenuFlyoutPresenterStyle(menu ? menu.MenuFlyoutPresenterStyle() : nullptr);
            value.OverlayInputPassThroughElement(view);
        }
        value.Placement(FlowDirection() == Xaml::FlowDirection::RightToLeft ?
            Primitives::FlyoutPlacementMode::LeftEdgeAlignedTop : Primitives::FlyoutPlacementMode::RightEdgeAlignedTop);
        Focus(Xaml::FocusState::Keyboard);
        value.as<Primitives::FlyoutBase>().ShowAt(element());
        if (view && value.IsOpen()) get_self<MenuFlyoutPresenter>(view)->expanded = self().as<Controls::MenuFlyoutSubItem>();
        else if (!value.IsOpen()) value.OverlayInputPassThroughElement(nullptr);
    }

    void MenuFlyoutSubItem::hover(bool enter)
    {
        if (timer) timer.Stop();
        if (!enter || expanded() || !Items().Size()) return;
        auto queue = DispatcherQueue();
        if (!queue) return;
        if (!timer)
        {
            timer = queue.CreateTimer();
            timer.IsRepeating(false);
            timer.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto item = weak.get(); item && item->over && item->XamlRoot()) item->invoke();
            });
        }
        UINT delay{ 400 };
        SystemParametersInfoW(SPI_GETMENUSHOWDELAY, 0, &delay, 0);
        timer.Interval(std::chrono::milliseconds(std::max(1u, delay)));
        timer.Start();
    }

    void MenuFlyoutSubItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        auto key = args.Key();
        if (key == (rtl ? Key::Left : Key::Right) || key == (rtl ? Key::GamepadDPadLeft : Key::GamepadDPadRight) ||
            key == Key::Enter || key == Key::Space || key == Key::GamepadA)
        {
            if (Items().Size())
            {
                args.Handled(true);
                invoke();
            }
        }
        else MenuFlyoutItemBase::OnKeyDown(args);
    }

    std::optional<bool> MenuFlyoutSubItem::check_state()
    {
        if (!RadioMenuFlyoutItem::GetAreCheckStatesEnabled(self().as<Controls::MenuFlyoutSubItem>())) return {};
        for (auto const& child : Items())
            if (auto item = child.try_as<Controls::RadioMenuFlyoutItem>(); item && item.IsChecked()) return true;
        return false;
    }

    void MenuFlyoutSubItem::update_state(bool transitions)
    {
        MenuFlyoutItemBase::update_state(transitions);
        if (applied && Template())
            if (auto checked = check_state()) go_to_state(*checked ? L"Checked" : L"Unchecked", transitions);
    }

    void MenuFlyoutSubItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        MenuFlyoutItemBase::replaced(key, old, next);
        if (&key == &RadioMenuFlyoutItem::AreCheckStatesEnabledDescriptor)
        {
            if (auto view = parent_presenter()) get_self<MenuFlyoutPresenter>(view)->refresh_columns();
            else update_state(true);
        }
        if ((&key == &IsEnabledDescriptor && !IsEnabled()) ||
            (&key == &VisibilityDescriptor && Visibility() != Xaml::Visibility::Visible)) collapse();
    }

    bool MenuFlyoutSubItem::has_icon() { return !!Icon(); }
}
#endif
