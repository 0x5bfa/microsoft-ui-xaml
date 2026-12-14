// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Button/Button.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ButtonBase/ButtonBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ButtonAutomationPeer/ButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/PointerRoutedEventArgs/PointerRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandBindings.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using namespace winrt::Windows::Foundation;

    void Button::clicked() { if (auto flyout = Flyout(); flyout && flyout != dismissedFlyout.get()) flyout.ShowAt(element()); }

    void Button::with_pointer_flyout(Input::PointerRoutedEventArgs const& args, PointerAction action)
    {
        struct Restore
        {
            weak_ref<Primitives::FlyoutBase>& value;
            weak_ref<Primitives::FlyoutBase> previous;
            ~Restore() { value = std::move(previous); }
        } restore{ dismissedFlyout, std::exchange(dismissedFlyout,
            get_self<Input::implementation::PointerRoutedEventArgs>(args)->dismissedFlyout) };
        if (action == PointerAction::Enter) ButtonBase::OnPointerEntered(args);
        else if (action == PointerAction::Down) ButtonBase::OnPointerPressed(args);
        else ButtonBase::OnPointerReleased(args);
    }

    void Button::OnPointerEntered(Input::PointerRoutedEventArgs const& args) { with_pointer_flyout(args, PointerAction::Enter); }
    void Button::OnPointerPressed(Input::PointerRoutedEventArgs const& args) { with_pointer_flyout(args, PointerAction::Down); }
    void Button::OnPointerReleased(Input::PointerRoutedEventArgs const& args) { with_pointer_flyout(args, PointerAction::Up); }

    Button::Peer Button::OnCreateAutomationPeer()
    {
        return Automation::Peers::ButtonAutomationPeer(self().as<Controls::Button>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

    ButtonBase::~ButtonBase()
    {
        try { unsubscribe_command(subscribed.get()); }
        catch (hresult_error const&) { /* The command has disconnected. */ }
    }

    void ButtonBase::subscribe_command(Input::ICommand const& cmd)
    {
        if (!cmd || command_token) return;
        auto token = cmd.CanExecuteChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto pin = weak.get()) pin->refresh_command();
        });
        // A custom event accessor can replace Command while adding the handler.
        if (Command() != cmd || command_token)
        {
            cmd.CanExecuteChanged(token);
            return;
        }
        command_token = token;
        // Only final release needs a weak lookup. Replacement and tree removal
        // also work for commands that do not implement IWeakReferenceSource.
        if (cmd.try_as<::IWeakReferenceSource>()) subscribed = cmd;
    }

    void ButtonBase::unsubscribe_command(Input::ICommand const& cmd)
    {
        auto token = std::exchange(command_token, std::nullopt);
        subscribed = {};
        if (token && cmd) cmd.CanExecuteChanged(*token);
    }

    void ButtonBase::changing_root(bool live)
    {
        auto cmd = Command();
        if (!live)
        {
            unsubscribe_command(cmd);
            return;
        }
        commanding::validate_for_tree(cmd);
        if (cmd && !command_token)
        {
            subscribe_command(cmd);
            // CanExecute may have changed while this button was detached.
            refresh_command();
        }
    }

    void ButtonBase::replaced(Property const& key, Object const& old, Object const& next)
    {
        ContentControl::replaced(key, old, next);
        if (applied && Template() && (&key == &IsPressedDescriptor || &key == &IsPointerOverDescriptor || &key == &IsEnabledDescriptor))
        {
            // A hosted button participates in the next layout pass. Detached
            // branches have no pending dispatcher work to keep them alive.
            if (auto surface = host(); surface && surface->composition) stateDirty = true;
            else update_state(true);
        }
        if (&key == &CommandDescriptor)
        {
            unsubscribe_command(old.try_as<Input::ICommand>());
            auto target = element();
            commanding::update_bindings(target, old, nullptr, ContentProperty());
            if (Command() != next) return;
            subscribe_command(next.try_as<Input::ICommand>());
            if (Command() != next) return;
            commanding::update_bindings(target, nullptr, next, ContentProperty());
        }
        if (&key == &CommandDescriptor || &key == &CommandParameterDescriptor) refresh_command();
    }

    void ButtonBase::prepare()
    {
        Control::prepare();
        if (applied && stateDirty) update_state(true);
    }

    void ButtonBase::update_state(bool transitions)
    {
        stateDirty = false;
        if (!Template()) return;
        auto state = !IsEnabled() ? L"Disabled" : IsPressed() ? L"Pressed" : IsPointerOver() ? L"PointerOver" : L"Normal";
        Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), state, transitions);
    }

    void ButtonBase::refresh_command()
    {
        auto revision = ++commandRevision;
        auto cmd = Command();
        bool canExecute = !cmd || cmd.CanExecute(CommandParameter());
        // A nested Command or CommandParameter change has already updated IsEnabled.
        if (revision != commandRevision) return;
        if (!canExecute) update(IsEnabledDescriptor, Source::Coercion, box_value(false));
        else update(IsEnabledDescriptor, Source::Coercion, std::nullopt);
    }

    void ButtonBase::pressed(bool value) { update(IsPressedDescriptor, Source::Inherited, box_value(value)); }
    void ButtonBase::OnPointerEntered(Input::PointerRoutedEventArgs const&)
    {
        update(IsPointerOverDescriptor, Source::Inherited, box_value(true));
        if (ClickMode() == Controls::ClickMode::Hover) { pressed(true); invoke(); }
    }
    void ButtonBase::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        update(IsPointerOverDescriptor, Source::Inherited, box_value(false));
        if (pressedKey == Key::None) pressed(false);
    }
    void ButtonBase::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (!enabled() || ClickMode() == Controls::ClickMode::Hover) return;
        auto properties = e.GetCurrentPoint(nullptr).Properties();
        if (properties.IsRightButtonPressed() || properties.IsBarrelButtonPressed()) return;
        e.Handled(true);
        Focus(Xaml::FocusState::Pointer);
        if (!CapturePointer(e.Pointer())) return;
        pressed(true);
        if (ClickMode() == Controls::ClickMode::Press) invoke();
    }
    void ButtonBase::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (!IsPressed() || ClickMode() == Controls::ClickMode::Hover) return;
        e.Handled(true);
        pressed(false);
        if (ClickMode() == Controls::ClickMode::Release) invoke();
    }
    void ButtonBase::OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) { if (pressedKey == Key::None) pressed(false); }
    void ButtonBase::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        if (FocusState() != Xaml::FocusState::Unfocused) return;
        pressedKey = Key::None;
        pressed(false);
    }

    void ButtonBase::OnKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        if (!enabled() || ClickMode() == Controls::ClickMode::Hover) return;
        auto key = e.Key();
        if (key != Key::Space && key != Key::Enter) return;
        e.Handled(true);
        if (pressedKey != Key::None) return;
        pressedKey = key;
        pressed(true);
        if (ClickMode() == Controls::ClickMode::Press) invoke();
    }

    void ButtonBase::OnKeyUp(Input::KeyRoutedEventArgs const& e)
    {
        if (pressedKey == Key::None || e.Key() != pressedKey) return;
        e.Handled(true);
        pressedKey = Key::None;
        // Click and command handlers still observe the pressed state on release.
        try { if (IsPressed() && ClickMode() == Controls::ClickMode::Release) invoke(); }
        catch (...) { pressed(false); throw; }
        if (pressedKey == Key::None) pressed(false);
    }

    void ButtonBase::invoke()
    {
        if (!enabled()) return;
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.ButtonBase.Click",
            self(), args.as<Xaml::RoutedEventArgs>());
        if (auto cmd = Command())
        {
            auto parameter = CommandParameter();
            if (cmd.CanExecute(parameter)) cmd.Execute(parameter);
        }
        clicked();
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
        if (auto current = peer.get())
            current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::InvokePatternOnInvoked);
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Node = Xaml::implementation::UIElement;

    AutomationPeer::Object ButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        return pattern == Pattern::Invoke ? get_strong().as<Object>() : nullptr;
    }

    void ButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }
}
