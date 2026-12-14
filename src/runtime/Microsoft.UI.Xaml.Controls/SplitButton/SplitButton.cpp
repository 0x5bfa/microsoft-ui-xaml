// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DropDownButton/DropDownButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SplitButton/SplitButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SplitButtonTestApi/SplitButtonTestApi.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ToggleSplitButton/ToggleSplitButton.mux.h"
#include "Controls.SplitButtonClickEventArgs.mux.g.h"
#include "Controls.ToggleSplitButtonIsCheckedChangedEventArgs.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/DropDownButtonAutomationPeer/DropDownButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SplitButtonAutomationPeer/SplitButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ToggleSplitButtonAutomationPeer/ToggleSplitButtonAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using namespace winrt::Windows::Foundation;

    namespace
    {
        using FlyoutType = Primitives::FlyoutBase;
        using FlyoutImpl = Primitives::implementation::FlyoutBase;
        using ButtonType = Primitives::ButtonBase;
        using AP = Automation::AutomationProperties;

        void expanded(Automation::Peers::AutomationPeer const& peer, bool open)
        {
            if (peer)
                peer.RaisePropertyChangedEvent(Automation::ExpandCollapsePatternIdentifiers::ExpandCollapseStateProperty(),
                    box_value(int32_t(!open)), box_value(int32_t(open)));
        }

        Controls::Grid button_grid()
        {
            Controls::Grid grid;
            grid.Name(L"RootGrid");
            grid.MinHeight(32);
            get_self<Xaml::implementation::FrameworkElement>(grid.as<Xaml::FrameworkElement>())->scopeRoot = true;
            for (auto unit : { GridUnitType::Star, GridUnitType::Auto })
            {
                Controls::ColumnDefinition column;
                column.Width({ 1, unit });
                grid.ColumnDefinitions().Append(column);
            }
            return grid;
        }

        Controls::FontIcon chevron()
        {
            Controls::FontIcon icon;
            icon.Name(L"ChevronIcon");
            icon.Glyph(L"\xE70D");
            icon.FontSize(12);
            icon.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
            icon.VerticalAlignment(Xaml::VerticalAlignment::Center);
            icon.IsHitTestVisible(false);
            AP::SetAccessibilityView(icon, Automation::Peers::AccessibilityView::Raw);
            return icon;
        }

        // ContentControl normally replaces its fallback visual on these changes.
        // Here the bound presenter or primary button owns that content.
        bool content_changed(ContentControl& control, Property const& key, Object const& old, Object const& next)
        {
            if (!control.applied || control.Template()) return false;
            if (&key != &ContentControl::ContentDescriptor && &key != &ContentControl::ContentTemplateDescriptor &&
                &key != &ContentControl::ContentTemplateSelectorDescriptor) return false;
            control.Control::replaced(key, old, next);
            auto overrides = control.self().as<Controls::IContentControlOverrides>();
            if (&key == &ContentControl::ContentDescriptor) overrides.OnContentChanged(old, next);
            else if (&key == &ContentControl::ContentTemplateDescriptor)
                overrides.OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
            else overrides.OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(),
                next.try_as<Controls::DataTemplateSelector>());
            return true;
        }
    }

    DropDownButton::DropDownButton()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::DropDownButton>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    DropDownButton::Peer DropDownButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::DropDownButtonAutomationPeer(self().as<Controls::DropDownButton>());
    }

    DropDownButton::Visual DropDownButton::default_content()
    {
        auto grid = button_grid();
        Controls::ContentPresenter content;
        content.Name(L"ContentPresenter");
        content.VerticalAlignment(Xaml::VerticalAlignment::Center);
        template_binding(content, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(content, Controls::ContentPresenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(content, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        grid.Children().Append(content);
        auto icon = chevron();
        icon.Margin({ 12, 0, 2, 0 });
        Controls::Grid::SetColumn(icon, 1);
        grid.Children().Append(icon);
        return grid;
    }

    void DropDownButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (content_changed(*this, key, old, next)) return;
        Button::replaced(key, old, next);
        if (&key != &FlyoutDescriptor) return;
        opened.revoke();
        closed.revoke();
        if (auto value = Flyout())
        {
            auto changed = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                    if (auto flyout = owner->Flyout()) expanded(owner->peer.get(), flyout.IsOpen());
            };
            opened = value.Opened(auto_revoke, changed);
            closed = value.Closed(auto_revoke, changed);
        }
    }

    SplitButton::SplitButton()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::SplitButton>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    SplitButton::~SplitButton()
    {
        try
        {
            primary.disconnect();
            secondary.disconnect();
            disconnect_flyout();
        }
        catch (hresult_error const&) { /* The flyout or template was disconnected. */ }
    }

    SplitButton::Peer SplitButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::SplitButtonAutomationPeer(self().as<Controls::SplitButton>());
    }

    SplitButton::Visual SplitButton::default_content()
    {
        auto grid = button_grid();
        Controls::Button main, more;
        main.Name(L"PrimaryButton");
        more.Name(L"SecondaryButton");
        for (auto const& part : { main, more })
        {
            part.IsTabStop(false);
            AP::SetAccessibilityView(part, Automation::Peers::AccessibilityView::Raw);
            template_binding(part, Controls::Control::IsEnabledProperty(), IsEnabledProperty());
            template_binding(part, Controls::Control::ForegroundProperty(), ForegroundProperty());
            grid.Children().Append(part);
        }
        template_binding(main, ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(main, ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(main, ContentProperty(), ContentProperty());
        template_binding(main, ButtonType::CommandParameterProperty(), CommandParameterProperty());
        template_binding(main, ButtonType::CommandProperty(), CommandProperty());
        main.Padding({ 12, 4, 8, 4 });
        more.Padding({ 8, 4, 12, 4 });
        more.Content(chevron());
        Controls::Grid::SetColumn(more, 1);
        return grid;
    }

    void SplitButton::Part::disconnect()
    {
        click.revoke();
        entered.revoke();
        exited.revoke();
        pointerPressed.revoke();
        released.revoke();
        canceled.revoke();
        captureLost.revoke();
        if (auto value = button.get())
        {
            value.UnregisterPropertyChangedCallback(ButtonType::IsPressedProperty(), pressed);
            value.UnregisterPropertyChangedCallback(ButtonType::IsPointerOverProperty(), over);
        }
        button = {};
    }

    void SplitButton::attach(Part& part, hstring const& name, bool main)
    {
        auto value = GetTemplateChild(name).try_as<Controls::Button>();
        if (!value) return;
        part.button = value;
        if (!main) AP::SetName(value, bar_resource(L"SplitButtonSecondaryButtonName", L"More Options"));
        part.click = value.Click(auto_revoke, [weak = get_weak(), main](auto const&, auto const&)
        {
            if (auto owner = weak.get(); owner && owner->enabled())
            {
                if (main) owner->primary_click();
                else owner->open();
            }
        });
        auto changed = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->update_state(true);
        };
        auto pointer = [weak = get_weak()](auto const&, Input::PointerRoutedEventArgs const& args)
        {
            if (auto owner = weak.get()) owner->update_pointer(args);
        };
        part.entered = value.PointerEntered(auto_revoke, pointer);
        part.exited = value.PointerExited(auto_revoke, pointer);
        part.pointerPressed = value.PointerPressed(auto_revoke, pointer);
        part.released = value.PointerReleased(auto_revoke, pointer);
        part.canceled = value.PointerCanceled(auto_revoke, pointer);
        part.captureLost = value.PointerCaptureLost(auto_revoke, pointer);
        part.pressed = value.RegisterPropertyChangedCallback(ButtonType::IsPressedProperty(), changed);
        part.over = value.RegisterPropertyChangedCallback(ButtonType::IsPointerOverProperty(), changed);
    }

    void SplitButton::OnApplyTemplate()
    {
        primary.disconnect();
        secondary.disconnect();
        attach(primary, L"PrimaryButton", true);
        attach(secondary, L"SecondaryButton", false);
        hasLoaded = true;
    }

    void SplitButton::disconnect_flyout()
    {
        opened.revoke();
        closed.revoke();
        if (auto value = attached.get())
            value.UnregisterPropertyChangedCallback(FlyoutType::PlacementProperty(), placementToken);
        attached = {};
    }

    void SplitButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (content_changed(*this, key, old, next)) return;
        if (&key == &TemplateDescriptor)
        {
            primary.disconnect();
            secondary.disconnect();
        }
        ContentControl::replaced(key, old, next);
        if (&key == &FlyoutDescriptor)
        {
            disconnect_flyout();
            if (auto value = Flyout())
            {
                auto changed = [weak = get_weak()](auto const&, auto const&)
                {
                    if (auto owner = weak.get())
                    {
                        owner->update_state(true);
                        if (auto flyout = owner->Flyout()) expanded(owner->peer.get(), flyout.IsOpen());
                    }
                };
                opened = value.Opened(auto_revoke, changed);
                closed = value.Closed(auto_revoke, changed);
                placementToken = value.RegisterPropertyChangedCallback(FlyoutType::PlacementProperty(),
                    [weak = get_weak()](auto const&, auto const&)
                    {
                        if (auto owner = weak.get()) owner->update_state(true);
                    });
                attached = value;
            }
        }
        if (&key == &IsEnabledDescriptor && !enabled()) pressedKey = Key::None;
        if (&key == &FlyoutDescriptor || &key == &IsEnabledDescriptor) update_state(true);
    }

    void SplitButton::update_state(bool transitions)
    {
        if (!applied) return;
        auto main = primary.button.get();
        auto more = secondary.button.get();
        auto flyout = Flyout();
        bool down = pressedKey != Key::None;
        bool selected = checked();
        hstring state = selected ? L"Checked" : L"Normal";
        if (!enabled()) state = L"Disabled";
        else if (flyout && flyout.IsOpen()) state = selected ? L"CheckedFlyoutOpen" : L"FlyoutOpen";
        else if (main && more)
        {
            if (touch || down)
            {
                if (main.IsPressed() || more.IsPressed() || down) state = selected ? L"CheckedTouchPressed" : L"TouchPressed";
            }
            else if (main.IsPressed()) state = selected ? L"CheckedPrimaryPressed" : L"PrimaryPressed";
            else if (main.IsPointerOver()) state = selected ? L"CheckedPrimaryPointerOver" : L"PrimaryPointerOver";
            else if (more.IsPressed()) state = selected ? L"CheckedSecondaryPressed" : L"SecondaryPressed";
            else if (more.IsPointerOver()) state = selected ? L"CheckedSecondaryPointerOver" : L"SecondaryPointerOver";
        }
        if (Template())
        {
            go_to_state(down ? L"SecondaryButtonSpan" : L"SecondaryButtonRight", transitions);
            go_to_state(state, transitions);
        }
        else if (main && more)
        {
            auto key = selected ? L"ToggleButtonBackgroundChecked" :
                !enabled() ? L"ButtonBackgroundDisabled" : L"ButtonBackground";
            for (auto const& part : { main, more })
            {
                bool pressed = touch || down ? main.IsPressed() || more.IsPressed() || down : part.IsPressed();
                auto resourceKey = enabled() && pressed ? L"ButtonBackgroundPressed" :
                    enabled() && !touch && part.IsPointerOver() ? L"ButtonBackgroundPointerOver" : key;
                part.SetThemeResourceBinding(Controls::Control::BackgroundProperty(), resourceKey);
            }
        }
    }

    void SplitButton::open()
    {
        auto flyout = Flyout();
        if (!flyout || flyout.IsOpen() || !enabled()) return;
        Primitives::FlyoutShowOptions options;
        options.Placement(Primitives::FlyoutPlacementMode::BottomEdgeAlignedLeft);
        flyout.ShowAt(element(), options);
    }

    void SplitButton::primary_click()
    {
        using Handler = TypedEventHandler<Controls::SplitButton, Controls::SplitButtonClickEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.SplitButton.Click",
            self().as<Controls::SplitButton>(), make<SplitButtonClickEventArgs>());
        if (auto current = peer.get()) current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::InvokePatternOnInvoked);
    }

    void SplitButton::execute()
    {
        if (auto command = Command())
        {
            auto parameter = CommandParameter();
            if (command.CanExecute(parameter)) command.Execute(parameter);
        }
    }

    void SplitButton::invoke()
    {
        if (!enabled()) return;
        if (auto main = primary.button.get())
            if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(main))
                if (auto provider = current.GetPattern(Automation::Peers::PatternInterface::Invoke).try_as<Automation::Provider::IInvokeProvider>())
                {
                    provider.Invoke();
                    return;
                }
        primary_click();
        execute();
    }

    void SplitButton::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        update_pointer(args);
    }

    void SplitButton::update_pointer(Input::PointerRoutedEventArgs const& args)
    {
        auto isTouch = UI::Private::Controls::implementation::SplitButtonTestApi::SimulateTouch() ||
            args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch;
        if (touch == isTouch) return;
        touch = isTouch;
        update_state(true);
    }

    void SplitButton::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        auto key = args.Key();
        if (enabled() && (key == Key::Enter || key == Key::Space || key == Key::GamepadA))
        {
            pressedKey = key;
            update_state(true);
            args.Handled(true);
        }
    }

    void SplitButton::OnKeyUp(Input::KeyRoutedEventArgs const& args)
    {
        if (!enabled()) return;
        auto key = args.Key();
        if (pressedKey != Key::None && key == pressedKey)
        {
            pressedKey = Key::None;
            update_state(true);
            args.Handled(true);
            primary_click();
            execute();
        }
        else if (key == Key::F4 || (key == Key::Down && (args.KeyStatus().IsMenuKeyDown || (GetKeyState(VK_MENU) & 0x8000))))
        {
            args.Handled(true);
            open();
        }
    }

    void SplitButton::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        pressedKey = Key::None;
        update_state(true);
    }

    ToggleSplitButton::ToggleSplitButton()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::ToggleSplitButton>())));
    }

    ToggleSplitButton::Peer ToggleSplitButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::ToggleSplitButtonAutomationPeer(self().as<Controls::ToggleSplitButton>());
    }

    void ToggleSplitButton::primary_click()
    {
        IsChecked(!IsChecked());
        SplitButton::primary_click();
    }

    void ToggleSplitButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        SplitButton::replaced(key, old, next);
        if (&key != &IsCheckedDescriptor) return;
        if (hasLoaded)
        {
            using Handler = TypedEventHandler<Controls::ToggleSplitButton, Controls::ToggleSplitButtonIsCheckedChangedEventArgs>;
            raise<Handler>(L"Microsoft.UI.Xaml.Controls.ToggleSplitButton.IsCheckedChanged",
                self().as<Controls::ToggleSplitButton>(), make<ToggleSplitButtonIsCheckedChangedEventArgs>());
            if (auto current = peer.get())
                current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(),
                    box_value(int32_t(unbox_value<bool>(old))), box_value(int32_t(unbox_value<bool>(next))));
        }
        update_state(true);
    }
}
