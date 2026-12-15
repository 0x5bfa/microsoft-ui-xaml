// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CommandBarFlyout/CommandBarFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/CommandBarFlyoutCommandBar/CommandBarFlyoutCommandBar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/CommandBarFlyoutCommandBarAutomationProperties/CommandBarFlyoutCommandBarAutomationProperties.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using AutomationBridge = CommandBarFlyoutCommandBarAutomationProperties;

    Xaml::DependencyProperty AutomationBridge::ControlTypeProperty()
    {
        // Static attached property with a change callback. A caller can set
        // it through SetValue or a style, bypassing the projected setter.
        using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;
        static std::mutex guard;
        static weak_ref<Xaml::DependencyProperty> cached;
        std::scoped_lock lock(guard);
        if (auto property = cached.get()) return property;
        auto metadata = Xaml::PropertyMetadata(box_value(Type::Custom),
            [](Xaml::DependencyObject const& sender, Xaml::DependencyPropertyChangedEventArgs const& args)
            {
                if (auto element = sender.try_as<Xaml::UIElement>())
                    Automation::AutomationProperties::SetAutomationControlType(element, unbox_value<Type>(args.NewValue()));
            });
        auto property = Xaml::DependencyProperty::RegisterAttached(L"ControlType",
            { hstring(name_of<Type>()), Kind::Metadata },
            { L"Microsoft.UI.Xaml.Controls.Primitives.CommandBarFlyoutCommandBarAutomationProperties", Kind::Metadata }, metadata);
        cached = property;
        return property;
    }

    AutomationBridge::Type AutomationBridge::GetControlType(Xaml::UIElement const& element)
    {
        if (!element) throw hresult_invalid_argument();
        return unbox_value<Type>(element.GetValue(ControlTypeProperty()));
    }

    void AutomationBridge::SetControlType(Xaml::UIElement const& element, Type const& value)
    {
        if (!element) throw hresult_invalid_argument();
        element.SetValue(ControlTypeProperty(), box_value(value));
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using FlyoutBar = Primitives::implementation::CommandBarFlyoutCommandBar;
    using Show = Primitives::FlyoutShowMode;

    CommandBarFlyout::CommandBarFlyout()
    {
        initialize(ShouldConstrainToRootBoundsDescriptor, box_value(false));
        initialize(AreOpenCloseAnimationsEnabledDescriptor, box_value(false));
    }

    Object CommandBarFlyout::initial(Property const& key)
    {
        if (&key == &PrimaryCommandsDescriptor || &key == &SecondaryCommandsDescriptor)
        {
            bool primary = &key == &PrimaryCommandsDescriptor;
            auto value = CommandBar::make_list({});
            auto& revoker = primary ? primaryChanged : secondaryChanged;
            revoker = value.VectorChanged(auto_revoke, [weak = get_weak(), primary](Commands const&, ChangeArgs const& args)
            {
                if (auto flyout = weak.get()) flyout->synchronize(primary, args);
            });
            initialize(key, value);
            return value;
        }
        return FlyoutBase::initial(key);
    }

    void CommandBarFlyout::synchronize(bool primary, ChangeArgs const& change)
    {
        auto bar = current.get();
        if (!bar) return;
        auto source = primary ? PrimaryCommands() : SecondaryCommands();
        auto target = primary ? bar.PrimaryCommands() : bar.SecondaryCommands();
        // Preserve the change kind and index on the presented command bar.
        using Change = winrt::Windows::Foundation::Collections::CollectionChange;
        auto index = change ? change.Index() : 0;
        switch (change ? change.CollectionChange() : Change::Reset)
        {
        case Change::ItemChanged:
            target.SetAt(index, source.GetAt(index));
            break;
        case Change::ItemInserted:
            target.InsertAt(index, source.GetAt(index));
            break;
        case Change::ItemRemoved:
            target.RemoveAt(index);
            break;
        case Change::Reset:
        {
            CommandBar::Commands commands;
            for (auto const& item : source) commands.push_back(item);
            target.ReplaceAll(commands);
            break;
        }
        }
        if (!bar.PrimaryCommands().Size() && bar.SecondaryCommands().Size()) bar.IsOpen(true);
    }

    void CommandBarFlyout::expand(Bar const& bar)
    {
        if (AlwaysExpanded())
        {
            mode = Show::Standard;
            ShowMode(Show::Standard);
        }
        bar.OverflowButtonVisibility(AlwaysExpanded() ? CommandBarOverflowButtonVisibility::Collapsed :
            CommandBarOverflowButtonVisibility::Auto);
        if (AlwaysExpanded() || mode == Show::Standard || mode == Show::Auto || !bar.PrimaryCommands().Size()) bar.IsOpen(true);
    }

    Controls::Control CommandBarFlyout::CreatePresenter()
    {
        mux::runtime::trace_control(*this, L"CommandBarFlyout", L"CreatePresenter");
        if (auto old = current.get()) get_self<FlyoutBar>(old)->release_commands();
        auto state = make_self<FlyoutBar>();
        auto bar = state.as<Bar>();
        auto sender = get_strong().as<Controls::CommandBarFlyout>();
        state->owner = sender;
        current.set(bar);
        synchronize(true);
        synchronize(false);
        expand(bar);
        bar.SystemBackdrop(SystemBackdrop());
        if (auto target = Target())
        {
            bar.FlowDirection(target.FlowDirection());
            bar.RequestedTheme(target.ActualTheme());
            bar.DataContext(target.DataContext());
        }
        Controls::FlyoutPresenter frame;
        frame.Background(nullptr);
        frame.Foreground(nullptr);
        frame.BorderBrush(nullptr);
        frame.BorderThickness({});
        frame.MinWidth(0);
        frame.MinHeight(0);
        frame.MaxWidth(INFINITY);
        frame.MaxHeight(INFINITY);
        frame.Padding({});
        frame.CornerRadius({});
        frame.IsTabStop(false);
        frame.IsDefaultShadowEnabled(false);
        frame.Translation({ 0, 0, 32 });
        if (bar.PrimaryCommands().Size()) frame.Shadow(Media::ThemeShadow());
        state->wrapper = frame;
        frame.Content(bar);
        frame.ApplyTemplate();
        bar.ApplyTemplate();
        closingEvent = sender.Closing(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
        {
            if (auto flyout = weak.get()) flyout->closing_requested(args);
        });
        return frame;
    }

    void CommandBarFlyout::closing_requested(Primitives::FlyoutBaseClosingEventArgs const& args)
    {
        if (args.Cancel() || afterAnimation) return;
        if (animatingClose) { args.Cancel(true); return; }
        auto bar = current.get();
        if (!bar) return;
        auto state = get_self<FlyoutBar>(bar);
        auto story = state->animation(false);
        if (!story) return;
        // FlyoutBase permits cancellation. Complete the close only after the
        // exit storyboard has finished and the first Closing call has returned.
        completed = story.Completed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto flyout = weak.get())
                if (auto queue = flyout->DispatcherQueue())
                    queue.TryEnqueue([weak]
                    {
                        if (auto owner = weak.get(); owner && owner->animatingClose && owner->IsOpen())
                        {
                            owner->completed.revoke();
                            owner->animatingClose = false;
                            owner->afterAnimation = true;
                            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ owner->afterAnimation };
                            owner->Hide();
                        }
                    });
        });
        state->play(story);
        animatingClose = true;
        args.Cancel(true);
    }

    void CommandBarFlyout::replaced(Property const& key, Object const& old, Object const& next)
    {
        mux::runtime::trace_control(*this, L"CommandBarFlyout", L"OnPropertyChanged", true, key.name);
        FlyoutBase::replaced(key, old, next);
        auto bar = current.get();
        if (!bar) return;
        if (&key == &SystemBackdropDescriptor) bar.SystemBackdrop(SystemBackdrop());
        if (&key == &AlwaysExpandedDescriptor) expand(bar);
        if (&key == &IsOpenDescriptor)
        {
            auto eventId = IsOpen() ? Automation::Peers::AutomationEvents::MenuOpened : Automation::Peers::AutomationEvents::MenuClosed;
            if (auto peer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(bar))
                peer.RaiseAutomationEvent(eventId);
            if (IsOpen())
            {
                auto state = get_self<FlyoutBar>(bar);
                if (auto story = state->animation(true)) state->play(story);
            }
        }
    }

    void CommandBarFlyout::dismissed()
    {
        mux::runtime::trace_control(*this, L"CommandBarFlyout", L"OnClosed");
        completed.revoke();
        closingEvent.revoke();
        animatingClose = false;
        auto bar = current.get();
        current.set(nullptr);
        if (bar) get_self<FlyoutBar>(bar)->release_commands();
    }

    void CommandBarFlyout::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        mux::runtime::trace_control(*this, L"CommandBarFlyout", L"OnProcessKeyboardAccelerators");
        if (!args) throw hresult_invalid_argument();
        for (auto const& list : { PrimaryCommands(), SecondaryCommands() })
            for (auto const& item : list)
            {
                if (args.Handled()) return;
                auto target = item.as<Xaml::UIElement>();
                if (target.Visibility() == Xaml::Visibility::Visible && Xaml::implementation::UIElement::node(target).enabled())
                    target.TryInvokeKeyboardAccelerator(args);
            }
    }
}
