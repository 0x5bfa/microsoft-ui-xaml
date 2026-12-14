// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AppBarButton/AppBarButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AppBarToggleButton/AppBarToggleButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AppBarSeparator/AppBarSeparator.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AppBarButtonAutomationPeer/AppBarButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AppBarToggleButtonAutomationPeer/AppBarToggleButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml.Input/PointerRoutedEventArgs/PointerRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandBindings.h"
#include "Controls.Primitives.AppBarButtonTemplateSettings.mux.g.h"
#include "Controls.Primitives.AppBarToggleButtonTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    namespace
    {
        using Position = CommandBarDefaultLabelPosition;
        using Source = Xaml::implementation::DependencyObject::Source;
        using Toggle = Primitives::implementation::ToggleButton;

        template<class T>
        using Settings = std::conditional_t<std::is_same_v<T, AppBarButton>,
            Primitives::implementation::AppBarButtonTemplateSettings, Primitives::implementation::AppBarToggleButtonTemplateSettings>;

        template<class T>
        Object button_default(T& item, Property const& key)
        {
            if (&key == &T::TemplateSettingsDescriptor)
            {
                auto value = make<Settings<T>>();
                item.initialize(key, value);
                return value;
            }
            if (&key == &T::KeyboardAcceleratorTextOverrideDescriptor) return box_value(accelerators::display_text(item.self()));
            if (&key == &T::KeyboardAcceleratorPlacementModeDescriptor) return box_value(Input::KeyboardAcceleratorPlacementMode::Hidden);
            if constexpr (std::is_same_v<T, AppBarButton>) return item.Button::initial(key);
            else return item.Toggle::initial(key);
        }

        template<class T>
        Xaml::UIElement button_content(T& item)
        {
            if (auto current = item.visual.get()) return current;
            Controls::StackPanel panel;
            panel.Name(L"RootGrid");
            get_self<Xaml::implementation::FrameworkElement>(panel.as<Xaml::FrameworkElement>())->scopeRoot = true;
            panel.IsHitTestVisible(false);
            panel.VerticalAlignment(Xaml::VerticalAlignment::Center);
            Controls::TextBlock check;
            check.Name(L"CheckGlyph");
            check.Width(20);
            panel.Children().Append(check);
            Controls::ContentPresenter icon;
            icon.Name(L"ContentViewbox");
            icon.MinHeight(20);
            icon.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
            item.template_binding(icon, Controls::ContentPresenter::ContentProperty(), T::IconProperty());
            panel.Children().Append(icon);
            Controls::TextBlock text;
            text.Name(L"TextLabel");
            text.HorizontalAlignment(Xaml::HorizontalAlignment::Center);
            item.template_binding(text, Controls::TextBlock::TextProperty(), T::LabelProperty());
            panel.Children().Append(text);
            Controls::TextBlock shortcut;
            shortcut.Name(L"KeyboardAcceleratorTextLabel");
            shortcut.Margin({ 16, 0, 0, 0 });
            panel.Children().Append(shortcut);
            Controls::TextBlock arrow;
            arrow.Name(L"SubItemChevron");
            arrow.Text(L"\u203a");
            panel.Children().Append(arrow);
            return panel;
        }

        template<class T>
        void button_state(T& item, bool transitions)
        {
            item.stateDirty = false;
            if (!item.applied) return;
            bool overflow = item.IsInOverflow();
            auto position = item.LabelPosition() == CommandBarLabelPosition::Collapsed ? Position::Collapsed : item.labelPosition;
            bool right = position == Position::Right;
            bool compact = position == Position::Bottom && item.IsCompact();
            bool hasFlyout{}, expanded{}, selected{}, indeterminate{};
            if constexpr (std::is_same_v<T, AppBarButton>)
            {
                auto flyout = item.Flyout();
                hasFlyout = !!flyout;
                expanded = flyout && flyout.IsOpen();
            }
            else
            {
                auto checked = item.IsChecked();
                selected = checked && checked.Value();
                indeterminate = !checked;
            }
            auto width = item.TemplateSettings().KeyboardAcceleratorTextMinWidth();
            // The LabelOnRight and overflow styles size to content. Leave the
            // local Width and animation layers available to the application.
            item.update(T::WidthDescriptor, Source::Template, overflow || right ?
                std::optional<Object>{ box_value(double(NAN)) } : std::nullopt);

            if (item.Template())
            {
                auto state = [&](hstring const& value)
                {
                    return VisualStateManager::GoToState(item.self().template as<Controls::Control>(), value, transitions);
                };
                auto interaction = !item.IsEnabled() ? L"Disabled" : item.IsPressed() ? L"Pressed" :
                    item.IsPointerOver() ? L"PointerOver" : L"Normal";
                if constexpr (std::is_same_v<T, AppBarButton>)
                {
                    state(interaction);
                    state(hasFlyout ? L"HasFlyout" : L"NoFlyout");
                }
                else
                {
                    auto value = indeterminate ? L"Indeterminate" : selected ? L"Checked" : L"Unchecked";
                    if (!state(hstring(value) + interaction))
                    {
                        state(interaction);
                        state(value);
                    }
                }
                if (overflow)
                {
                    bool both = item.showToggles && std::is_same_v<T, AppBarButton>;
                    state(item.showIcons ? (both ? L"OverflowWithToggleButtonsAndMenuIcons" : L"OverflowWithMenuIcons") :
                        (both ? L"OverflowWithToggleButtons" : L"Overflow"));
                    if (item.IsEnabled())
                        state(expanded ? L"OverflowSubMenuOpened" :
                            item.IsPressed() ? (selected ? L"OverflowCheckedPressed" : L"OverflowPressed") :
                            item.IsPointerOver() ? (selected ? L"OverflowCheckedPointerOver" : L"OverflowPointerOver") :
                            selected ? L"OverflowChecked" : L"OverflowNormal");
                }
                else state(right ? L"LabelOnRight" : position == Position::Collapsed ? L"LabelCollapsed" :
                    compact ? L"Compact" : L"FullSize");
                bool touch{};
                if (auto surface = item.host())
                    for (auto const& entry : surface->pointers)
                        if (auto pointer = entry.second->pointer)
                            touch |= pointer.PointerDeviceType() == UI::Input::PointerDeviceType::Touch;
                state(touch ? L"TouchInputMode" : L"InputModeDefault");
                state(overflow && width > 0 ? L"KeyboardAcceleratorTextVisible" : L"KeyboardAcceleratorTextCollapsed");
                return;
            }

            Controls::StackPanel panel = item.visual.get().template try_as<Controls::StackPanel>();
            if (!panel) return;
            auto parts = panel.Children();
            panel.Orientation(overflow || right ? Orientation::Horizontal : Orientation::Vertical);
            panel.Spacing(overflow || right ? 8 : 4);
            bool flyoutPrimary = item.flyoutLabels.has_value() && !overflow;
            bool labeled = flyoutPrimary && *item.flyoutLabels;
            panel.Margin(flyoutPrimary ? Xaml::Thickness{} : Xaml::Thickness{ 8, 6, 8, 6 });
            panel.Width(flyoutPrimary ? (labeled ? 60. : 40.) : NAN);
            panel.MinHeight(flyoutPrimary ? (labeled ? 52 : 40) : overflow ? 24 : 36);
            panel.MinWidth(flyoutPrimary || overflow || right ? 0 : 52);
            panel.Opacity(!item.IsEnabled() ? .4 : item.IsPressed() ? .65 : item.IsPointerOver() ? .85 : 1.);
            auto visible = [](bool show) { return show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed; };
            auto check = parts.GetAt(0).as<Controls::TextBlock>();
            check.Text(selected ? L"\u2713" : indeterminate ? L"\u2212" : L"");
            check.Visibility(visible(overflow ? item.showToggles : selected || indeterminate));
            parts.GetAt(1).Visibility(visible(!overflow || item.showIcons));
            parts.GetAt(1).as<Controls::ContentPresenter>().MinWidth(overflow ? 20 : 0);
            parts.GetAt(2).Visibility(visible(flyoutPrimary ? labeled :
                overflow || right || (!compact && position != Position::Collapsed)));
            auto shortcut = parts.GetAt(3).as<Controls::TextBlock>();
            shortcut.Text(item.KeyboardAcceleratorTextOverride());
            shortcut.MinWidth(width);
            shortcut.Visibility(visible(overflow && width > 0));
            parts.GetAt(4).Visibility(visible(overflow && hasFlyout));
        }

        template<class T>
        void button_change(T& item, Property const& key, Object const& old, Object const& next)
        {
            if (&key == &T::CommandDescriptor && item.Command() == next)
                commanding::update_bindings(item.element(), old, next, T::LabelProperty(), T::IconProperty());

            if (&key == &T::LabelDescriptor || &key == &T::IsInOverflowDescriptor ||
                &key == &T::KeyboardAcceleratorTextOverrideDescriptor || &key == &descriptor(accelerators::collection_property()))
            {
                auto text = item.KeyboardAcceleratorTextOverride();
                std::optional<Object> tip;
                if (!item.IsInOverflow() && !text.empty()) tip = box_value(item.Label() + L" (" + text + L")");
                item.update(descriptor(Controls::ToolTipService::ToolTipProperty()), Source::Inherited, tip);
                item.update_state(true);
                item.InvalidateMeasure();
            }
            if (&key == &T::IsCompactDescriptor || &key == &T::LabelPositionDescriptor || &key == &T::IconDescriptor ||
                &key == &T::IsEnabledDescriptor || &key == &T::IsPointerOverDescriptor || &key == &T::IsPressedDescriptor)
                item.update_state(true);
        }

        template<class T>
        void configure_item(T& item, Position position, bool icons, bool toggles, double width,
            std::optional<bool> flyoutLabels)
        {
            auto value = item.TemplateSettings();
            if (position == item.labelPosition && icons == item.showIcons && toggles == item.showToggles &&
                width == value.KeyboardAcceleratorTextMinWidth() && flyoutLabels == item.flyoutLabels) return;
            item.flyoutLabels = flyoutLabels;
            item.labelPosition = position;
            item.showIcons = icons;
            item.showToggles = toggles;
            get_self<Settings<T>>(value)->update(Settings<T>::KeyboardAcceleratorTextMinWidthDescriptor, Source::Inherited, box_value(width));
            item.update_state(false);
            item.InvalidateMeasure();
        }

        template<class T>
        double measure_shortcut(T& item)
        {
            auto text = item.KeyboardAcceleratorTextOverride();
            if (text.empty()) return 0;
            item.ApplyTemplate();
            auto block = item.GetTemplateChild(L"KeyboardAcceleratorTextLabel").template try_as<Controls::TextBlock>();
            // Measure without the previous shared column width, so it can shrink.
            Controls::TextBlock probe;
            if (block)
            {
                probe.FontSize(block.FontSize());
                if (auto font = block.FontFamily()) probe.FontFamily(font);
            }
            probe.Text(text);
            probe.Measure({ INFINITY, INFINITY });
            return probe.DesiredSize().Width;
        }
    }

    AppBarButton::AppBarButton()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::AppBarButton>())));
    }

    AppBarToggleButton::AppBarToggleButton()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::AppBarToggleButton>())));
    }

    Object AppBarButton::initial(Property const& key) { return button_default(*this, key); }
    Object AppBarToggleButton::initial(Property const& key) { return button_default(*this, key); }
    Xaml::UIElement AppBarButton::default_content() { return button_content(*this); }
    Xaml::UIElement AppBarToggleButton::default_content() { return button_content(*this); }
    void AppBarButton::update_state(bool transitions) { button_state(*this, transitions); }
    void AppBarToggleButton::update_state(bool transitions) { button_state(*this, transitions); }
    double AppBarButton::accelerator_width() { return measure_shortcut(*this); }
    double AppBarToggleButton::accelerator_width() { return measure_shortcut(*this); }
    void AppBarButton::configure(Position position, bool icons, bool toggles, double width,
        std::optional<bool> flyoutLabels)
    {
        configure_item(*this, position, icons, toggles, width, flyoutLabels);
    }
    void AppBarToggleButton::configure(Position position, bool icons, bool toggles, double width,
        std::optional<bool> flyoutLabels)
    {
        configure_item(*this, position, icons, toggles, width, flyoutLabels);
    }

    void AppBarButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        Button::replaced(key, old, next);
        button_change(*this, key, old, next);
        if (&key != &FlyoutDescriptor) return;
        opened.revoke();
        closed.revoke();
        if (auto flyout = Flyout())
        {
            auto changed = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto item = weak.get())
                {
                    item->update_state(true);
                    if (auto current = item->peer.get())
                    {
                        bool open = item->Flyout() && item->Flyout().IsOpen();
                        current.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(),
                            box_value(int32_t(!open)), box_value(int32_t(open)));
                    }
                }
            };
            opened = flyout.Opened(auto_revoke, changed);
            closed = flyout.Closed(auto_revoke, changed);
        }
        update_state(true);
    }

    void AppBarToggleButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        Toggle::replaced(key, old, next);
        button_change(*this, key, old, next);
        if (&key != &IsCheckedDescriptor) return;
        update_state(true);
        if (auto current = peer.get())
        {
            auto state = [](Object const& value) { return box_value(value ? int32_t(unbox_value<bool>(value)) : 2); };
            current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(), state(old), state(next));
        }
    }

    void AppBarButton::invoke()
    {
        if (!enabled()) return;
        if (auto close = execute; close && !Flyout()) close();
        Button::invoke();
    }

    void AppBarToggleButton::invoke()
    {
        if (!enabled()) return;
        if (auto close = execute) close();
        Toggle::invoke();
    }

    void AppBarButton::clicked()
    {
        auto flyout = Flyout();
        if (!flyout || flyout.IsOpen() || flyout == dismissedFlyout.get()) return;
        if (IsInOverflow())
        {
            Primitives::FlyoutShowOptions options;
            options.Placement(FlowDirection() == Xaml::FlowDirection::RightToLeft ?
                Primitives::FlyoutPlacementMode::LeftEdgeAlignedTop : Primitives::FlyoutPlacementMode::RightEdgeAlignedTop);
            flyout.ShowAt(element(), options);
            return;
        }
        Button::clicked();
    }

    void AppBarButton::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        Button::OnPointerEntered(args);
        if (enabled() && IsInOverflow() && Flyout() && args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Mouse &&
            Flyout() != get_self<Input::implementation::PointerRoutedEventArgs>(args)->dismissedFlyout.get())
            clicked();
    }

    void AppBarButton::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        Button::OnKeyDown(args);
        if (args.Handled() || !enabled() || !Flyout()) return;
        if (args.Key() == (IsInOverflow() ? (FlowDirection() == Xaml::FlowDirection::RightToLeft ? Key::Left : Key::Right) : Key::Down))
        {
            clicked();
            args.Handled(true);
        }
    }

    Object AppBarSeparator::initial(Property const& key)
    {
        if (&key == &IsTabStopDescriptor) return box_value(false);
        return Control::initial(key);
    }

    Xaml::UIElement AppBarSeparator::default_content()
    {
        Controls::Border line;
        line.Background(Media::SolidColorBrush({ 96, 128, 128, 128 }));
        return line;
    }

    void AppBarSeparator::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &IsCompactDescriptor || &key == &IsInOverflowDescriptor) update_state(true);
    }

    void AppBarSeparator::update_state(bool transitions)
    {
        if (!applied) return;
        if (Template()) go_to_state(IsInOverflow() ? L"Overflow" : IsCompact() ? L"Compact" : L"FullSize", transitions);
        else if (auto line = visual.get().try_as<Controls::Border>())
        {
            line.Width(IsInOverflow() ? NAN : 1.);
            line.Height(IsInOverflow() ? 1. : 24.);
            line.Margin(IsInOverflow() ? Xaml::Thickness{ 0, 4, 0, 4 } : Xaml::Thickness{ 8, 12, 8, 12 });
        }
    }

    AppBarButton::Peer AppBarButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::AppBarButtonAutomationPeer(self().as<Controls::AppBarButton>());
    }

    AppBarToggleButton::Peer AppBarToggleButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::AppBarToggleButtonAutomationPeer(self().as<Controls::AppBarToggleButton>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    namespace
    {
        bool command_focusable(Controls::Control const& item)
        {
            if (!item || (!item.IsEnabled() && !item.AllowFocusWhenDisabled())) return false;
            bool inBar{};
            for (auto const& parent : mux::runtime::route(item))
            {
                if (parent.Visibility() != Xaml::Visibility::Visible) return false;
                if (parent.try_as<Controls::CommandBar>()) inBar = true;
            }
            return item.IsTabStop() || (inBar && item.IsLoaded());
        }

        hstring accelerator(hstring const& value, hstring const& fallback)
        {
            if (!value.empty()) return value;
            std::wstring_view text{ fallback };
            auto first = text.find_first_not_of(L" \r\n\t");
            if (first == text.npos) return {};
            return hstring(text.substr(first, text.find_last_not_of(L" \r\n\t") - first + 1));
        }
    }

    hstring AppBarButtonAutomationPeer::GetNameCore()
    {
        auto item = Owner().try_as<Controls::AppBarButton>();
        if (!item) return {};
        auto name = Automation::AutomationProperties::GetName(item);
        return name.empty() ? item.Label() : name;
    }

    hstring AppBarToggleButtonAutomationPeer::GetNameCore()
    {
        auto item = Owner().try_as<Controls::AppBarToggleButton>();
        if (!item) return {};
        auto name = Automation::AutomationProperties::GetName(item);
        return name.empty() ? item.Label() : name;
    }

    hstring AppBarButtonAutomationPeer::GetLocalizedControlTypeCore()
    {
        auto item = Owner();
        auto type = item ? Automation::AutomationProperties::GetLocalizedControlType(item) : hstring{};
        if (!type.empty()) return type;
        return Controls::implementation::bar_resource(L"UIA_AP_APPBAR_BUTTON", L"app bar button");
    }

    hstring AppBarToggleButtonAutomationPeer::GetLocalizedControlTypeCore()
    {
        auto item = Owner();
        auto type = item ? Automation::AutomationProperties::GetLocalizedControlType(item) : hstring{};
        if (!type.empty()) return type;
        return Controls::implementation::bar_resource(L"UIA_AP_APPBAR_TOGGLEBUTTON", L"app bar toggle button");
    }

    hstring AppBarButtonAutomationPeer::GetAcceleratorKeyCore()
    {
        auto item = Owner().try_as<Controls::AppBarButton>();
        return item ? accelerator(ButtonAutomationPeer::GetAcceleratorKeyCore(), item.KeyboardAcceleratorTextOverride()) : hstring{};
    }

    hstring AppBarToggleButtonAutomationPeer::GetAcceleratorKeyCore()
    {
        auto item = Owner().try_as<Controls::AppBarToggleButton>();
        return item ? accelerator(ToggleButtonAutomationPeer::GetAcceleratorKeyCore(), item.KeyboardAcceleratorTextOverride()) : hstring{};
    }

    bool AppBarButtonAutomationPeer::IsKeyboardFocusableCore() { return command_focusable(Owner().try_as<Controls::Control>()); }
    bool AppBarToggleButtonAutomationPeer::IsKeyboardFocusableCore() { return command_focusable(Owner().try_as<Controls::Control>()); }

    AutomationPeer::Object AppBarButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern != Pattern::ExpandCollapse) return ButtonAutomationPeer::GetPatternCore(pattern);
        auto item = Owner().try_as<Controls::AppBarButton>();
        return item && item.Flyout() ? get_strong().as<Object>() : nullptr;
    }

    Automation::ExpandCollapseState AppBarButtonAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().try_as<Controls::AppBarButton>();
        return item && item.Flyout() && item.Flyout().IsOpen() ?
            Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

    void AppBarButtonAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        if (auto item = Owner().try_as<Controls::AppBarButton>()) get_self<Controls::implementation::AppBarButton>(item)->clicked();
    }

    void AppBarButtonAutomationPeer::Collapse()
    {
        if (auto item = Owner().try_as<Controls::AppBarButton>())
            if (auto flyout = item.Flyout()) flyout.Hide();
    }
}
