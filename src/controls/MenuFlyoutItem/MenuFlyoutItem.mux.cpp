// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/MenuFlyout/MenuFlyout.mux.h"
#include "controls/MenuFlyoutItem/MenuFlyoutItem.mux.h"
#include "controls/MenuFlyoutPresenter/MenuFlyoutPresenter.mux.h"
#include "controls/ToggleMenuFlyoutItem/ToggleMenuFlyoutItem.mux.h"
#include "controls/RadioMenuFlyoutItem/RadioMenuFlyoutItem.mux.h"
#include "Controls.Primitives.MenuFlyoutItemTemplateSettings.mux.g.h"
#include "runtime/AutomationProperty/AutomationProperty.mux.h"
#include "runtime/MenuFlyoutItemAutomationPeer/MenuFlyoutItemAutomationPeer.mux.h"
#include "runtime/ToggleMenuFlyoutItemAutomationPeer/ToggleMenuFlyoutItemAutomationPeer.mux.h"
#include "runtime/RoutedEventArgs/RoutedEventArgs.mux.h"
#include <UIAutomation.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using CommandType = Input::XamlUICommand;

    Object MenuFlyoutItem::initial(Property const& key)
    {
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
        try { disconnect_command(); }
        catch (hresult_error const&) { /* The command has disconnected. */ }
    }

    void MenuFlyoutItem::disconnect_command()
    {
        if (auto cmd = subscribed.get())
        {
            cmd.CanExecuteChanged(commandToken);
            if (auto source = cmd.try_as<CommandType>())
                for (auto const& [dp, token] : commandProperties) source.UnregisterPropertyChangedCallback(dp, token);
        }
        commandProperties.clear();
        subscribed = {};
    }

    void MenuFlyoutItem::refresh_command()
    {
        auto cmd = Command();
        if (cmd && !cmd.CanExecute(CommandParameter()))
            update(IsEnabledDescriptor, Source::Coercion, box_value(false));
        else update(IsEnabledDescriptor, Source::Coercion, std::nullopt);
    }

    static hstring accelerator_label(Input::KeyboardAccelerator const& accelerator)
    {
        using Mods = winrt::Windows::System::VirtualKeyModifiers;
        auto modifiers = accelerator.Modifiers();
        std::wstring label;
        if ((modifiers & Mods::Control) != Mods::None) label += L"Ctrl+";
        if ((modifiers & Mods::Menu) != Mods::None) label += L"Alt+";
        if ((modifiers & Mods::Shift) != Mods::None) label += L"Shift+";
        if ((modifiers & Mods::Windows) != Mods::None) label += L"Win+";
        wchar_t key[128]{};
        auto scan = MapVirtualKeyW(UINT(accelerator.Key()), MAPVK_VK_TO_VSC_EX);
        if (!GetKeyNameTextW(LONG((scan & 0xff) << 16 | (scan & 0xff00 ? 1 << 24 : 0)), key, 128)) return {};
        return hstring(label + key);
    }

    void MenuFlyoutItem::command_property(Identifier const& key)
    {
        // Publish command defaults below style and local values. Removing a
        // command leaves application values and bindings intact.
        auto source = Command().try_as<CommandType>();
        if (key == CommandType::LabelProperty() || key == CommandType::AccessKeyProperty())
            update(key == CommandType::LabelProperty() ? TextDescriptor : AccessKeyDescriptor,
                Source::Inherited, source ? std::optional<Object>(source.GetValue(key)) : std::nullopt);
        else if (key == CommandType::DescriptionProperty())
        {
            auto description = source ? std::optional<Object>(source.GetValue(key)) : std::nullopt;
            update(descriptor(Automation::AutomationProperties::HelpTextProperty()), Source::Inherited, description);
            update(descriptor(Controls::ToolTipService::ToolTipProperty()), Source::Inherited, description);
        }
        else if (key == CommandType::IconSourceProperty())
        {
            auto icon = source ? source.IconSource() : nullptr;
            if (icon) update(IconDescriptor, Source::Inherited, icon.CreateIconElement());
            else update(IconDescriptor, Source::Inherited, std::nullopt);
        }
        else if (key == CommandType::KeyboardAcceleratorsProperty())
        {
            auto keys = source ? source.KeyboardAccelerators() : nullptr;
            if (keys && keys.Size())
                update(KeyboardAcceleratorTextOverrideDescriptor, Source::Inherited, box_value(accelerator_label(keys.GetAt(0))));
            else update(KeyboardAcceleratorTextOverrideDescriptor, Source::Inherited, std::nullopt);
        }
    }

    void MenuFlyoutItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        MenuFlyoutItemBase::replaced(key, old, next);
        if (&key == &CommandDescriptor)
        {
            disconnect_command();
            if (auto command = Command())
            {
                commandToken = command.CanExecuteChanged([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto item = weak.get()) item->refresh_command();
                });
                subscribed = command;
            }
            auto source = next.try_as<CommandType>();
            if (source || old.try_as<CommandType>())
            {
                for (auto const& dp : { CommandType::LabelProperty(), CommandType::IconSourceProperty(),
                    CommandType::AccessKeyProperty(), CommandType::DescriptionProperty(), CommandType::KeyboardAcceleratorsProperty() })
                {
                    if (Command() != next) break;
                    if (source)
                    {
                        auto token = source.RegisterPropertyChangedCallback(dp, [weak = get_weak()](auto const&, auto const& property)
                        {
                            if (auto item = weak.get()) item->command_property(property);
                        });
                        commandProperties.emplace_back(dp, token);
                    }
                    command_property(dp);
                }
            }
        }
        if (&key == &CommandDescriptor || &key == &CommandParameterDescriptor) refresh_command();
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
        raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.MenuFlyoutItem.Click", self(), args.as<Xaml::RoutedEventArgs>());
        if (auto current = peer.get())
            current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::InvokePatternOnInvoked);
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
            if (auto current = peer.get())
                current.RaisePropertyChangedEvent(make<Automation::implementation::AutomationProperty>(UIA_ToggleToggleStatePropertyId),
                    box_value(int32_t(unbox_value<bool>(old))), box_value(int32_t(unbox_value<bool>(next))));
        }
    }

    thread_local std::map<hstring, weak_ref<Controls::RadioMenuFlyoutItem>> RadioMenuFlyoutItem::selections;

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

    void RadioMenuFlyoutItem::loaded(bool live, bool deferred)
    {
        if (live) select();
        else forget(GroupName());
        MenuFlyoutItem::loaded(live, deferred);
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
