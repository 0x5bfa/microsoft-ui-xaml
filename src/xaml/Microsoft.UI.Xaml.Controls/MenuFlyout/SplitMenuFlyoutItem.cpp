// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/SplitMenuFlyoutItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ButtonBase/ButtonBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyout.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutSubItem.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SplitMenuFlyoutItemAutomationPeer/SplitMenuFlyoutItemAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using AP = Automation::AutomationProperties;
    using PeerFactory = Automation::Peers::FrameworkElementAutomationPeer;

    SplitMenuFlyoutItem::~SplitMenuFlyoutItem()
    {
        try { detach(); }
        catch (hresult_error const&) { /* The template may already have disconnected. */ }
    }

    SplitMenuFlyoutItem::Visual SplitMenuFlyoutItem::default_content()
    {
        Controls::Grid grid;
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        for (auto unit : { GridUnitType::Star, GridUnitType::Auto })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            grid.ColumnDefinitions().Append(column);
        }
        Controls::Button main, more;
        main.Name(L"PrimaryButton");
        more.Name(L"SecondaryButton");
        more.Width(38);
        Controls::Grid::SetColumn(more, 1);
        for (auto const& part : { main, more })
        {
            part.HorizontalAlignment(Xaml::HorizontalAlignment::Stretch);
            part.VerticalAlignment(Xaml::VerticalAlignment::Stretch);
            template_binding(part, Controls::Control::IsEnabledProperty(), IsEnabledProperty());
            template_binding(part, Controls::Control::ForegroundProperty(), ForegroundProperty());
            grid.Children().Append(part);
        }
        Controls::FontIcon chevron;
        chevron.Name(L"FlyoutButtonChevron");
        chevron.Glyph(L"\xE974");
        chevron.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
        chevron.FontSize(12);
        chevron.MirroredWhenRightToLeft(true);
        chevron.IsHitTestVisible(false);
        AP::SetAccessibilityView(chevron, Automation::Peers::AccessibilityView::Raw);
        more.Content(chevron);
        Controls::Border divider;
        divider.Name(L"SeparatorGrid");
        divider.Width(1);
        divider.Height(18);
        divider.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        divider.IsHitTestVisible(false);
        if (auto brush = resource(L"SplitMenuFlyoutItemButtonDividerBrush")) divider.Background(brush->try_as<Media::Brush>());
        else divider.Background(Media::SolidColorBrush({ 96, 128, 128, 128 }));
        grid.Children().Append(divider);
        // Share the icon, check mark and accelerator columns with all other menu items.
        auto label = MenuFlyoutItemBase::default_content();
        get_self<Xaml::implementation::FrameworkElement>(label.as<Element>())->scopeRoot = false;
        grid.Children().Append(label);
        return grid;
    }

    void SplitMenuFlyoutItem::Part::detach()
    {
        entered.revoke();
        exited.revoke();
        click.revoke();
        if (auto part = button.get())
        {
            part.UnregisterPropertyChangedCallback(ButtonPart::IsPressedProperty(), pressed);
            part.UnregisterPropertyChangedCallback(ButtonPart::IsPointerOverProperty(), over);
        }
        button = {};
    }

    void SplitMenuFlyoutItem::detach()
    {
        if (timer) timer.Stop();
        if (auto main = primary_button())
            if (auto buttonPeer = PeerFactory::FromElement(main); buttonPeer && buttonPeer.EventsSource() == peer.get())
                buttonPeer.EventsSource(nullptr);
        primary.detach();
        secondary.detach();
    }

    void SplitMenuFlyoutItem::attach(Part& part, hstring const& name, bool more)
    {
        auto value = GetTemplateChild(name).try_as<ButtonPart>();
        if (!value) return;
        part.button = value;
        part.click = value.Click(auto_revoke, [weak = get_weak(), more](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->click(more);
        });
        part.entered = value.PointerEntered(auto_revoke, [weak = get_weak(), more](auto const&, Input::PointerRoutedEventArgs const& args)
        {
            if (auto owner = weak.get(); owner && args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Touch)
                owner->schedule(more);
        });
        part.exited = value.PointerExited(auto_revoke, [weak = get_weak(), more](auto const&, auto const&)
        {
            if (auto owner = weak.get(); owner && more) owner->schedule(false);
        });
        auto changed = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->update_state(true);
        };
        part.pressed = value.RegisterPropertyChangedCallback(ButtonPart::IsPressedProperty(), changed);
        part.over = value.RegisterPropertyChangedCallback(ButtonPart::IsPointerOverProperty(), changed);
    }

    void SplitMenuFlyoutItem::OnApplyTemplate()
    {
        detach();
        MenuFlyoutItem::OnApplyTemplate();
        attach(primary, L"PrimaryButton", false);
        attach(secondary, L"SecondaryButton", true);
        if (auto main = primary_button())
        {
            AP::SetAutomationId(main, L"SplitMenuFlyoutItemPrimaryButton");
            if (AP::GetName(self()).empty() && !AP::GetName(main).empty()) AP::SetName(self(), AP::GetName(main));
            if (auto buttonPeer = PeerFactory::CreatePeerForElement(main); buttonPeer && !buttonPeer.EventsSource())
                buttonPeer.EventsSource(PeerFactory::CreatePeerForElement(self()));
        }
        auto more = secondary.button.get();
        customName = more && !AP::GetName(more).empty();
        update_name();
    }

    void SplitMenuFlyoutItem::update_name()
    {
        auto button = secondary.button.get();
        if (!button || customName) return;
        auto label = AP::GetName(self());
        if (label.empty()) label = Text();
        bool open = expanded();
        std::wstring format{ mux::runtime::localized_string(open ? 5337 : 5303,
            open ? L"Less app bar for %s" : L"More options for %s") };
        if (auto index = format.find(L"%s"); index != std::wstring::npos) format.replace(index, 2, label.c_str());
        AP::SetName(button, hstring(format));
    }

    void SplitMenuFlyoutItem::click(bool more)
    {
        if (!enabled()) return;
        if (more)
        {
            if (expanded()) collapse();
            else expand();
        }
        else
        {
            invoke();
            if (auto main = primary_button())
            {
                using Impl = Primitives::implementation::ButtonBase;
                get_self<Impl>(main)->update(Impl::IsPointerOverDescriptor, Source::Inherited, box_value(false));
            }
        }
    }

    void SplitMenuFlyoutItem::update_state(bool transitions)
    {
        MenuFlyoutItem::update_state(transitions);
        if (!applied || !Template() || !enabled() || expanded()) return;
        auto main = primary_button();
        auto more = secondary.button.get();
        go_to_state(main && main.IsPressed() ? L"PrimaryPressed" : more && more.IsPressed() ? L"SecondaryPressed" :
            main && main.IsPointerOver() ? L"PrimaryPointerOver" : more && more.IsPointerOver() ? L"SecondaryPointerOver" :
            L"Normal", transitions);
    }

    SplitMenuFlyoutItem::Peer SplitMenuFlyoutItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::SplitMenuFlyoutItemAutomationPeer(self().as<Controls::SplitMenuFlyoutItem>());
    }

    SplitMenuFlyoutItem::List SplitMenuFlyoutItem::Items()
    {
        return ensure_menu().Items();
    }

    Controls::MenuFlyout SplitMenuFlyoutItem::ensure_menu()
    {
        if (auto menu = submenu.get()) return menu;
        Controls::MenuFlyout menu;
        auto changed = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto item = weak.get()) item->menu_changed();
        };
        menu.Opened(changed);
        menu.Closed(changed);

        auto items = get_self<ObjectVector<Controls::MenuFlyoutItemBase>>(menu.Items());
        // Keep MenuFlyout's validation and coalesce edits while the submenu is visible.
        items->changed = [weak = get_weak()](auto const& old, auto const& next)
        {
            if (auto item = weak.get())
            {
                for (auto const& previous : old)
                    if (std::find(next.begin(), next.end(), previous) == next.end())
                        node(previous).update(StyleDescriptor, Source::Template, std::nullopt);
                item->refresh_items();
            }
        };
        submenu.set(menu);
        return menu;
    }

    void SplitMenuFlyoutItem::refresh_items()
    {
        if (refreshPending) return;
        auto refresh = [weak = get_weak()]
        {
            if (auto item = weak.get())
            {
                item->refreshPending = false;
                auto menu = item->submenu.get();
                auto impl = get_self<MenuFlyout>(menu);
                if (auto view = impl->presenter.get().try_as<Controls::MenuFlyoutPresenter>())
                    impl->refresh(view);
                item->refresh_style();
            }
        };
        auto queue = DispatcherQueue();
        if (expanded() && queue)
        {
            refreshPending = true;
            if (queue.TryEnqueue(refresh)) return;
        }
        refresh();
    }

    void SplitMenuFlyoutItem::refresh_style()
    {
        auto menu = submenu.get();
        if (!menu) return;
        auto style = SubMenuItemStyle();
        // The template layer lets a locally styled item retain precedence.
        for (auto const& item : menu.Items())
            node(item).update(StyleDescriptor, Source::Template, style ? std::optional<Object>{ style } : std::nullopt);
        auto presenterStyle = SubMenuPresenterStyle();
        if (!presenterStyle)
            if (auto parent = get_self<MenuFlyout>(menu)->parentMenu.get()) presenterStyle = parent.MenuFlyoutPresenterStyle();
        if (menu.MenuFlyoutPresenterStyle() != presenterStyle) menu.MenuFlyoutPresenterStyle(presenterStyle);
    }

    void SplitMenuFlyoutItem::menu_changed()
    {
        bool open = expanded();
        auto menu = submenu.get();
        auto parent = parent_presenter();
        enteredMenu.revoke();
        exitedMenu.revoke();
        if (timer) timer.Stop();
        if (open)
        {
            if (parent) get_self<MenuFlyoutPresenter>(parent)->activeSplit = self().as<Controls::SplitMenuFlyoutItem>();
            if (auto view = get_self<MenuFlyout>(menu)->presenter.get())
            {
                if (parent)
                {
                    view.Language(parent.Language());
                    view.DataContext(parent.DataContext());
                    view.RequestedTheme(parent.RequestedTheme());
                    view.ElementSoundMode(parent.ElementSoundMode());
                }
                enteredMenu = view.PointerEntered(auto_revoke, [weak = get_weak()](auto const&, auto const&)
                {
                    if (auto item = weak.get(); item && item->timer) item->timer.Stop();
                });
                exitedMenu = view.PointerExited(auto_revoke, [weak = get_weak()](auto const&, auto const&)
                {
                    if (auto item = weak.get()) item->schedule(false);
                });
            }
        }
        else
        {
            menu.OverlayInputPassThroughElement(nullptr);
            if (parent)
            {
                auto& active = get_self<MenuFlyoutPresenter>(parent)->activeSplit;
                if (active.get() == self())
                {
                    active = {};
                    if (parent.XamlRoot() && enabled() && Visibility() == Xaml::Visibility::Visible)
                        focus_part(true, Xaml::FocusState::Programmatic);
                }
            }
        }
        update_name();
        update_state(true);
        if (Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
            if (auto current = PeerFactory::CreatePeerForElement(self()))
                current.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(),
                    box_value(int32_t(!open)), box_value(int32_t(open)));
    }

    bool SplitMenuFlyoutItem::expanded()
    {
        auto menu = submenu.get();
        return menu && menu.IsOpen();
    }

    void SplitMenuFlyoutItem::expand()
    {
        if (timer) timer.Stop();
        if (!enabled() || expanded() || !XamlRoot() || !Items().Size()) return;
        auto menu = ensure_menu();
        if (auto view = parent_presenter())
        {
            auto presenter = get_self<MenuFlyoutPresenter>(view);
            if (!presenter->close_split()) return;
            if (auto other = presenter->expanded.get())
            {
                auto item = get_self<MenuFlyoutSubItem>(other);
                item->collapse();
                if (item->expanded()) return;
            }
            auto parent = presenter->menu.get();
            get_self<MenuFlyout>(menu)->parentMenu = parent;
            menu.SystemBackdrop(parent ? parent.SystemBackdrop() : nullptr);
            menu.OverlayInputPassThroughElement(view);
        }
        refresh_style();
        menu.Placement(FlowDirection() == Xaml::FlowDirection::RightToLeft ?
            Primitives::FlyoutPlacementMode::LeftEdgeAlignedTop : Primitives::FlyoutPlacementMode::RightEdgeAlignedTop);
        focus_part(true, Xaml::FocusState::Programmatic);
        try { menu.as<Primitives::FlyoutBase>().ShowAt(element()); }
        catch (...)
        {
            menu.OverlayInputPassThroughElement(nullptr);
            throw;
        }
        if (!menu.IsOpen()) menu.OverlayInputPassThroughElement(nullptr);
    }

    void SplitMenuFlyoutItem::collapse()
    {
        if (timer) timer.Stop();
        if (auto menu = submenu.get()) menu.Hide();
    }

    void SplitMenuFlyoutItem::schedule(bool open)
    {
        if (timer) timer.Stop();
        if (open == expanded() || !enabled() || !XamlRoot()) return;
        auto queue = DispatcherQueue();
        if (!queue) return;
        openOnTick = open;
        if (!timer)
        {
            timer = queue.CreateTimer();
            timer.IsRepeating(false);
            timer.Tick([weak = get_weak()](auto const&, auto const&)
            {
                auto item = weak.get();
                if (!item || !item->XamlRoot()) return;
                if (item->openOnTick) item->expand();
                else
                {
                    auto menu = item->submenu.get();
                    if (!menu) return;
                    auto view = get_self<MenuFlyout>(menu)->presenter.get().try_as<Controls::MenuFlyoutPresenter>();
                    if (view)
                    {
                        auto child = get_self<MenuFlyoutPresenter>(view);
                        if (child->activeSplit.get() || child->expanded.get()) return;
                    }
                    item->collapse();
                }
            });
        }
        UINT delay{ 400 };
        SystemParametersInfoW(SPI_GETMENUSHOWDELAY, 0, &delay, 0);
        timer.Interval(std::chrono::milliseconds(std::max(1u, delay)));
        timer.Start();
    }

    void SplitMenuFlyoutItem::changing_root(bool live)
    {
        if (!live) collapse();
        MenuFlyoutItem::changing_root(live);
    }

    void SplitMenuFlyoutItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) detach();
        MenuFlyoutItem::replaced(key, old, next);
        if (&key == &TextDescriptor || &key == &descriptor(AP::NameProperty())) update_name();
        if (&key == &SubMenuItemStyleDescriptor || &key == &SubMenuPresenterStyleDescriptor) refresh_style();
        if ((&key == &IsEnabledDescriptor && !enabled()) ||
            (&key == &VisibilityDescriptor && Visibility() != Xaml::Visibility::Visible)) collapse();
    }

    void SplitMenuFlyoutItem::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        MenuFlyoutItem::OnProcessKeyboardAccelerators(args);
        if (!args.Handled() && submenu.get()) submenu.get().TryInvokeKeyboardAccelerator(args);
    }

    bool SplitMenuFlyoutItem::focus_part(bool more, Xaml::FocusState state)
    {
        ApplyTemplate();
        auto target = more ? secondary.button.get() : primary_button();
        return target && target.Focus(state);
    }

    void SplitMenuFlyoutItem::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        MenuFlyoutItem::OnGotFocus(args);
        auto state = FocusState();
        if (state == Xaml::FocusState::Keyboard || state == Xaml::FocusState::Programmatic)
            focus_part(false, state);
    }

    void SplitMenuFlyoutItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !enabled()) return;
        auto key = args.Key();
        bool left = key == Key::Left || key == Key::GamepadDPadLeft || key == Key::GamepadLeftThumbstickLeft;
        bool right = key == Key::Right || key == Key::GamepadDPadRight || key == Key::GamepadLeftThumbstickRight;
        bool up = key == Key::Up || key == Key::GamepadDPadUp || key == Key::GamepadLeftThumbstickUp;
        bool down = key == Key::Down || key == Key::GamepadDPadDown || key == Key::GamepadLeftThumbstickDown;
        auto main = primary_button();
        auto more = secondary.button.get();
        if ((left || up) && more && more.FocusState() != Xaml::FocusState::Unfocused)
            args.Handled(focus_part(false, Xaml::FocusState::Keyboard));
        else if ((right || down) && main && main.FocusState() != Xaml::FocusState::Unfocused)
            args.Handled(focus_part(true, Xaml::FocusState::Keyboard));
        else if (FlowDirection() == Xaml::FlowDirection::RightToLeft ? left : right)
        {
            expand();
            args.Handled(expanded());
        }
        else MenuFlyoutItem::OnKeyDown(args);
    }

    void SplitMenuFlyoutItem::OnKeyUp(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !enabled()) return;
        auto more = secondary.button.get();
        if (pressedKey != Key::None && args.Key() == pressedKey && more && more.FocusState() != Xaml::FocusState::Unfocused)
        {
            pressedKey = Key::None;
            args.Handled(true);
            click(true);
        }
        else MenuFlyoutItem::OnKeyUp(args);
    }

    SplitMenuFlyoutItem::ButtonPart SplitMenuFlyoutItem::primary_button() { return primary.button.get(); }
}
