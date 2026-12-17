// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutItemBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutSeparator.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutSubItem.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    Controls::MenuFlyoutPresenter MenuFlyoutItemBase::parent_presenter()
    {
        return Controls::ItemsControl::GetItemsOwner(self()).try_as<Controls::MenuFlyoutPresenter>();
    }

    void MenuFlyoutItemBase::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        if (!actionable() || !enabled()) return;
        over = true;
        if (args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Touch)
        {
            if (auto view = parent_presenter())
            {
                auto previous = get_self<MenuFlyoutPresenter>(view)->expanded.get();
                if (previous && previous != self()) get_self<MenuFlyoutSubItem>(previous)->collapse();
            }
            Focus(Xaml::FocusState::Pointer);
            hover(true);
        }
        update_state(true);
    }

    void MenuFlyoutItemBase::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        over = pressed = false;
        hover(false);
        update_state(true);
    }

    void MenuFlyoutItemBase::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        if (!actionable() || !enabled()) return;
        args.Handled(true);
        Focus(Xaml::FocusState::Pointer);
        pressed = true;
        update_state(true);
    }

    void MenuFlyoutItemBase::OnPointerReleased(Input::PointerRoutedEventArgs const& args)
    {
        if (!std::exchange(pressed, false)) return;
        args.Handled(true);
        update_state(true);
        if (enabled()) invoke();
    }

    void MenuFlyoutItemBase::OnPointerCaptureLost(Input::PointerRoutedEventArgs const&)
    {
        pressed = false;
        update_state(true);
    }

    void MenuFlyoutItemBase::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!actionable() || !enabled()) return;
        auto key = args.Key();
        if (key != Key::Enter && key != Key::Space && key != Key::GamepadA) return;
        if (pressedKey == Key::None) pressedKey = key;
        args.Handled(true);
        update_state(true);
    }

    void MenuFlyoutItemBase::OnKeyUp(Input::KeyRoutedEventArgs const& args)
    {
        if (pressedKey == Key::None || pressedKey != args.Key()) return;
        pressedKey = Key::None;
        args.Handled(true);
        update_state(true);
        if (enabled()) invoke();
    }

    void MenuFlyoutItemBase::OnGotFocus(Xaml::RoutedEventArgs const&) { update_state(true); }

    void MenuFlyoutItemBase::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        pressedKey = Key::None;
        pressed = false;
        update_state(true);
    }

    void MenuFlyoutItemBase::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &IsEnabledDescriptor || &key == &VisibilityDescriptor)
        {
            if (!enabled() || Visibility() == Xaml::Visibility::Collapsed)
            {
                over = pressed = false;
                pressedKey = Key::None;
                hover(false);
            }
            update_state(true);
        }
        if (&key == &VisibilityDescriptor || key.name == L"Icon" || key.name == L"KeyboardAcceleratorTextOverride")
            if (auto view = parent_presenter()) get_self<MenuFlyoutPresenter>(view)->refresh_columns();
    }

    void MenuFlyoutItemBase::paint(Surface& surface, Rect const& rect, double opacity)
    {
        Control::paint(surface, rect, opacity);
        if (!Template())
            if (auto brush = stateBrush.get()) surface.box(rect, brush, nullptr, {}, opacity, CornerRadius(), BackgroundSizing());
    }

    void MenuFlyoutItemBase::update_state(bool transitions)
    {
        if (!applied || !actionable()) return;
        auto view = parent_presenter();
        auto parent = view ? get_self<MenuFlyoutPresenter>(view) : nullptr;
        auto check = check_state();
        bool showCheck = check.has_value() || (parent && parent->checks);
        bool showIcon = has_icon() || (parent && parent->icons);
        bool showShortcut = parent && parent->shortcuts;
        if (auto item = self().try_as<Controls::MenuFlyoutItem>())
            showShortcut |= !item.KeyboardAcceleratorTextOverride().empty();

        if (auto label = mark.get())
        {
            label.Visibility(showCheck ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            label.Text(check.value_or(false) ? (self().try_as<Controls::RadioMenuFlyoutItem>() ? L"\u2022" : L"\u2713") : L"");
        }
        if (auto icon = iconPart.get()) icon.Visibility(showIcon ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        if (auto text = shortcut.get()) text.Visibility(showShortcut ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        if (auto glyph = arrow.get()) glyph.Text(FlowDirection() == Xaml::FlowDirection::RightToLeft ? L"\u2039" : L"\u203a");
        if (!Template())
        {
            bool down = pressed || pressedKey != Key::None;
            Media::Brush brush{ nullptr };
            if (enabled() && (down || over || expanded() || FocusState() == Xaml::FocusState::Keyboard))
            {
                if (auto themed = resource(down ? L"MenuFlyoutItemBackgroundPressed" : L"MenuFlyoutItemBackgroundPointerOver"))
                    brush = themed->try_as<Media::Brush>();
                if (!brush) brush = Media::SolidColorBrush({ uint8_t(down ? 80 : 48), 128, 128, 128 });
            }
            if (stateBrush.get() != brush)
            {
                stateBrush.set(brush);
                InvalidateMeasure();
            }
            return;
        }
        stateBrush.set(nullptr);
        auto state = [&](wchar_t const* name) { go_to_state(name, transitions); };
        state(!enabled() ? L"Disabled" : expanded() ? L"SubMenuOpened" : pressed || pressedKey != Key::None ?
            L"Pressed" : over ? L"PointerOver" : L"Normal");
        state(FocusState() == Xaml::FocusState::Unfocused || !enabled() ? L"Unfocused" :
            FocusState() == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused");
        state(showCheck ? (showIcon ? L"CheckAndIconPlaceholder" : L"CheckPlaceholder") :
            (showIcon ? L"IconPlaceholder" : L"NoPlaceholder"));
        if (check)
            state(showIcon ? (*check ? L"CheckedWithIcon" : L"UncheckedWithIcon") : (*check ? L"Checked" : L"Unchecked"));
        state(parent && parent->narrow() ? L"NarrowPadding" : L"DefaultPadding");
        state(showShortcut ? L"KeyboardAcceleratorTextVisible" : L"KeyboardAcceleratorTextCollapsed");
    }

    MenuFlyoutItemBase::Visual MenuFlyoutItemBase::default_content()
    {
        Controls::Grid row;
        row.MinHeight(32);
        row.Margin({ 12, 0, 12, 0 });
        row.IsHitTestVisible(false);
        get_self<Xaml::implementation::FrameworkElement>(row.as<Element>())->scopeRoot = true;
        auto append = [&](Element const& child, GridUnitType unit = GridUnitType::Auto)
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            Controls::Grid::SetColumn(child, int(row.ColumnDefinitions().Size()));
            row.ColumnDefinitions().Append(column);
            child.VerticalAlignment(Xaml::VerticalAlignment::Center);
            row.Children().Append(child);
        };
        Controls::TextBlock check;
        check.Width(24);
        mark = check;
        append(check);
        Controls::ContentPresenter icon;
        icon.Width(24);
        iconPart = icon;
        append(icon);
        Controls::TextBlock text;
        text.Name(L"TextBlock");
        append(text, GridUnitType::Star);
        bool sub = !!self().try_as<Controls::MenuFlyoutSubItem>();
        template_binding(icon, Controls::ContentPresenter::ContentProperty(), sub ?
            Controls::MenuFlyoutSubItem::IconProperty() : Controls::MenuFlyoutItem::IconProperty());
        template_binding(text, Controls::TextBlock::TextProperty(), sub ?
            Controls::MenuFlyoutSubItem::TextProperty() : Controls::MenuFlyoutItem::TextProperty());
        Controls::TextBlock suffix;
        suffix.Margin({ 24, 0, 0, 0 });
        if (sub) arrow = suffix;
        else
        {
            shortcut = suffix;
            suffix.Name(L"KeyboardAcceleratorTextBlock");
            template_binding(suffix, Controls::TextBlock::TextProperty(), Controls::MenuFlyoutItem::KeyboardAcceleratorTextOverrideProperty());
        }
        append(suffix);
        return row;
    }

#define WINUI_XAML_MENUFLYOUTITEMBASE
#include "xaml/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyoutSeparator.cpp"
#undef WINUI_XAML_MENUFLYOUTITEMBASE

    void MenuFlyoutItemBase::OnPointerCanceled(Input::PointerRoutedEventArgs const& args) { OnPointerCaptureLost(args); }

    bool MenuFlyoutItemBase::actionable() const { return true; }

    bool MenuFlyoutItemBase::expanded() { return false; }

    std::optional<bool> MenuFlyoutItemBase::check_state() { return {}; }

    bool MenuFlyoutItemBase::has_icon() { return false; }

    void MenuFlyoutItemBase::hover(bool) {}
}
