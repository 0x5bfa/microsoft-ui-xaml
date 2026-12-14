// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyout/MenuFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyoutItem/MenuFlyoutItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MenuFlyoutPresenter/MenuFlyoutPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ToggleMenuFlyoutItem/ToggleMenuFlyoutItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RadioMenuFlyoutItem/RadioMenuFlyoutItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "Controls.Primitives.MenuFlyoutItemTemplateSettings.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandBindings.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/MenuFlyoutItemAutomationPeer/MenuFlyoutItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ToggleMenuFlyoutItemAutomationPeer/ToggleMenuFlyoutItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    Object MenuFlyoutItem::initial(Property const& key)
    {
        if (&key == &KeyboardAcceleratorTextOverrideDescriptor) return box_value(accelerators::display_text(self()));
        if (&key == &KeyboardAcceleratorPlacementModeDescriptor) return box_value(Input::KeyboardAcceleratorPlacementMode::Hidden);
        if (&key == &TemplateSettingsDescriptor)
        {
            auto settings = make<Primitives::implementation::MenuFlyoutItemTemplateSettings>();
            initialize(key, settings);
            return settings;
        }
        return MenuFlyoutItemBase::initial(key);
    }

    MenuFlyoutItem::~MenuFlyoutItem()
    {
        try { unsubscribe_command(subscribed.get()); }
        catch (hresult_error const&) { /* The command has disconnected. */ }
    }

    void MenuFlyoutItem::subscribe_command(Input::ICommand const& cmd)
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

    void MenuFlyoutItem::unsubscribe_command(Input::ICommand const& cmd)
    {
        auto token = std::exchange(command_token, std::nullopt);
        subscribed = {};
        if (token && cmd) cmd.CanExecuteChanged(*token);
    }

    void MenuFlyoutItem::changing_root(bool live)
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
            // CanExecute may have changed while this item was detached.
            refresh_command();
        }
    }

    void MenuFlyoutItem::refresh_command()
    {
        auto revision = ++commandRevision;
        auto cmd = Command();
        bool canExecute = !cmd || cmd.CanExecute(CommandParameter());
        // A nested Command or CommandParameter change has already updated IsEnabled.
        if (revision != commandRevision) return;
        if (!canExecute) update(IsEnabledDescriptor, Source::Coercion, box_value(false));
        else update(IsEnabledDescriptor, Source::Coercion, std::nullopt);
    }

    void MenuFlyoutItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        MenuFlyoutItemBase::replaced(key, old, next);
        if (&key == &CommandDescriptor)
        {
            unsubscribe_command(old.try_as<Input::ICommand>());
            auto target = element();
            commanding::update_bindings(target, old, nullptr, TextProperty(), IconProperty());
            if (Command() != next) return;
            subscribe_command(next.try_as<Input::ICommand>());
            if (Command() != next) return;
            commanding::update_bindings(target, nullptr, next, TextProperty(), IconProperty());
        }
        if (&key == &CommandDescriptor || &key == &CommandParameterDescriptor) refresh_command();
        if (&key == &descriptor(accelerators::collection_property()))
        {
            if (auto text = shortcut.get()) text.Text(KeyboardAcceleratorTextOverride());
            if (auto view = parent_presenter()) get_self<MenuFlyoutPresenter>(view)->refresh_columns();
        }
    }

    double MenuFlyoutItem::accelerator_width()
    {
        ApplyTemplate();
        if (auto block = GetTemplateChild(L"KeyboardAcceleratorTextBlock").try_as<Controls::TextBlock>())
        {
            block.Measure({ INFINITY, INFINITY });
            auto margin = block.Margin();
            return std::max(0., block.DesiredSize().Width - margin.Left - margin.Right);
        }
        return 0;
    }

    void MenuFlyoutItem::accelerator_width(double width)
    {
        auto settings = get_self<Primitives::implementation::MenuFlyoutItemTemplateSettings>(TemplateSettings());
        settings->update(settings->KeyboardAcceleratorTextMinWidthDescriptor, Source::Inherited, box_value(width));
        if (auto block = shortcut.get()) block.MinWidth(width);
    }

    void MenuFlyoutItem::invoke()
    {
        if (!enabled()) return;
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
        raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.MenuFlyoutItem.Click", self(), args.as<Xaml::RoutedEventArgs>());
        constexpr auto invoked = Automation::Peers::AutomationEvents::InvokePatternOnInvoked;
        if (Peer::ListenerExists(invoked))
            if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
                current.RaiseAutomationEvent(invoked);
        if (auto command = Command())
        {
            auto parameter = CommandParameter();
            if (command.CanExecute(parameter)) command.Execute(parameter);
        }
        if (auto view = parent_presenter())
            if (auto owner = get_self<MenuFlyoutPresenter>(view)->menu.get())
                get_self<MenuFlyout>(owner)->close_chain();
    }

    MenuFlyoutItem::Peer MenuFlyoutItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::MenuFlyoutItemAutomationPeer(self().as<Controls::MenuFlyoutItem>());
    }

    ToggleMenuFlyoutItem::Peer ToggleMenuFlyoutItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::ToggleMenuFlyoutItemAutomationPeer(self().as<Controls::ToggleMenuFlyoutItem>());
    }

    void ToggleMenuFlyoutItem::invoke()
    {
        if (!enabled()) return;
        IsChecked(!IsChecked());
        MenuFlyoutItem::invoke();
    }

    void ToggleMenuFlyoutItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        MenuFlyoutItem::replaced(key, old, next);
        if (&key == &IsCheckedDescriptor)
        {
            update_state(true);
            if (Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
                if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
                    current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(),
                        box_value(int32_t(unbox_value<bool>(old))), box_value(int32_t(unbox_value<bool>(next))));
        }
    }

    thread_local std::map<hstring, weak_ref<Controls::RadioMenuFlyoutItem>> RadioMenuFlyoutItem::selections;

    RadioMenuFlyoutItem::RadioMenuFlyoutItem()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::RadioMenuFlyoutItem>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
    }

    void RadioMenuFlyoutItem::forget(hstring const& name)
    {
        auto it = selections.find(name);
        if (it != selections.end() && it->second.get() == self()) selections.erase(it);
    }

    void RadioMenuFlyoutItem::select()
    {
        if (!IsChecked()) return;
        auto& selection = selections[GroupName()];
        auto previous = selection.get();
        auto item = self().as<Controls::RadioMenuFlyoutItem>();
        selection = item;
        // Publish before unchecking. Reentrant property callbacks may select another item.
        if (previous && previous != item) previous.IsChecked(false);
    }

    void RadioMenuFlyoutItem::changing_root(bool live)
    {
        MenuFlyoutItem::changing_root(live);
        // A composition host can skip Loaded when the item has no listeners.
        // Restore the group even when a flyout reuses an already checked item.
        if (live) select();
        else forget(GroupName());
    }

    void RadioMenuFlyoutItem::invoke()
    {
        if (!enabled()) return;
        IsChecked(true);
        MenuFlyoutItem::invoke();
    }

    void RadioMenuFlyoutItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        MenuFlyoutItem::replaced(key, old, next);
        if (&key == &GroupNameDescriptor) forget(unbox_value<hstring>(old));
        if (&key == &GroupNameDescriptor || &key == &IsCheckedDescriptor)
        {
            if (IsChecked()) select();
            else forget(GroupName());
            update_state(true);
        }
    }
}
