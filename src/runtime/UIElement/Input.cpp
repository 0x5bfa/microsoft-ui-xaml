// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.types.g.h"

namespace mux::runtime
{
    using namespace winrt;
    using Node = xaml::implementation::UIElement;

    Visuals route(Visual source)
    {
        Visuals path;
        for (; source; source = Node::node(source).visual_parent()) path.push_back(source);
        return path;
    }

    bool Host::key(Key value, bool down, winrt::Windows::UI::Core::CorePhysicalKeyStatus status)
    {
        auto target = focused.get();
        if (!target || !root) return false;
        auto args = make_self<xaml::Input::implementation::KeyRoutedEventArgs>();
        args->original.set(target);
        args->key = value;
        args->status = status;
        args->status.IsKeyReleased = !down;
        auto event = args.as<xaml::Input::KeyRoutedEventArgs>();
        auto path = route(target);
        for (auto it = path.rbegin(); it != path.rend(); ++it) Node::node(*it).dispatch_key(event, down, true);
        for (auto& node : path) Node::node(node).dispatch_key(event, down, false);
        return event.Handled();
    }

    bool Host::focus(Visual const& value, xaml::FocusState state)
    {
        if (value && (!root || value.XamlRoot() != root || !Node::node(value).enabled() ||
            value.Visibility() != xaml::Visibility::Visible)) return false;
        // Each island remembers its logical target while a different input site
        // has keyboard focus. Window activation is a separate notification.
        auto old = focused.get();
        auto controller = composition && root ? input::InputFocusController::GetForIsland(root.ContentIsland()) :
            input::InputFocusController{ nullptr };
        bool active = !controller || controller.HasFocus();
        if (old == value && (!value || active)) return true;
        focused = value;
        if (old && old != value) Node::node(old).set_focus(xaml::FocusState::Unfocused, active);
        if (!value || focused.get() != value) return !value;
        auto& target = Node::node(value);
        target.set_focus(state, active);
        if (!active && focused.get() == value)
        {
            if (!controller.TrySetFocus())
            {
                if (focused.get() == value) focus(nullptr, xaml::FocusState::Unfocused);
                return false;
            }
            if (focused.get() == value) target.notify_focus(true);
        }
        return focused.get() == value;
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool UIElement::Focus(Xaml::FocusState const& state)
    {
        return host() && state != Xaml::FocusState::Unfocused && host()->focus(self(), state);
    }

    void UIElement::set_focus(Xaml::FocusState state, bool notify)
    {
        update(FocusStateDescriptor, Source::Inherited, box_value(state));
        if (notify) notify_focus(state != Xaml::FocusState::Unfocused);
    }

    void UIElement::notify_focus(bool got)
    {
        if (got && peer.get()) peer.get().RaiseAutomationEvent(Automation::Peers::AutomationEvents::AutomationFocusChanged);
        auto args = make_self<RoutedEventArgs>();
        args->original.set(self());
        auto value = args.as<Xaml::RoutedEventArgs>();
        auto dispatch = [path = mux::runtime::route(self()), value, got]
        {
            for (auto const& item : path)
            {
                auto& target = node(item);
                target.on_focus(value, got);
                target.raise<Xaml::RoutedEventHandler>(got ? L"Microsoft.UI.Xaml.UIElement.GotFocus" :
                    L"Microsoft.UI.Xaml.UIElement.LostFocus", item, value);
            }
        };
        if (auto owner = host(); owner && owner->composition)
            DispatcherQueue().TryEnqueue(UI::Dispatching::DispatcherQueuePriority::Low, dispatch);
        else dispatch();
    }

    void UIElement::AddHandler(Xaml::RoutedEvent const& id, Object const& handler, bool too)
    {
        if (!id || !handler) throw hresult_invalid_argument();
        auto event = get_self<RoutedEvent>(id);
        auto token = event->add(*this, event->name, handler, too);
        handlers.emplace(token.value, std::pair{ event->name, get_abi(handler) });
    }

    void UIElement::RemoveHandler(Xaml::RoutedEvent const& id, Object const& handler)
    {
        if (!id) throw hresult_invalid_argument();
        auto name = get_self<RoutedEvent>(id)->name;
        for (auto it = handlers.begin(); it != handlers.end(); ++it)
            if (it->second.first == name && it->second.second == get_abi(handler))
            {
                RemoveEvent(name, event_token{ it->first });
                handlers.erase(it);
                return;
            }
    }

    void UIElement::dispatch_key(Input::KeyRoutedEventArgs const& e, bool down, bool preview)
    {
        if (!e.Handled()) on_key(e, down, preview);
        auto name = preview ? (down ? L"Microsoft.UI.Xaml.UIElement.PreviewKeyDown" : L"Microsoft.UI.Xaml.UIElement.PreviewKeyUp") :
            (down ? L"Microsoft.UI.Xaml.UIElement.KeyDown" : L"Microsoft.UI.Xaml.UIElement.KeyUp");
        raise<Input::KeyEventHandler>(name, self(), e);
    }

    void UIElement::dispatch_pointer(Input::PointerRoutedEventArgs const& e, PointerAction action)
    {
        if (!e.Handled()) on_pointer(e, action);
        static constexpr std::wstring_view names[] = {
            L"Microsoft.UI.Xaml.UIElement.PointerEntered", L"Microsoft.UI.Xaml.UIElement.PointerMoved",
            L"Microsoft.UI.Xaml.UIElement.PointerPressed", L"Microsoft.UI.Xaml.UIElement.PointerReleased",
            L"Microsoft.UI.Xaml.UIElement.PointerExited", L"Microsoft.UI.Xaml.UIElement.PointerCanceled",
            L"Microsoft.UI.Xaml.UIElement.PointerCaptureLost", L"Microsoft.UI.Xaml.UIElement.PointerWheelChanged"
        };
        raise<Input::PointerEventHandler>(names[int(action)], self(), e);
    }
}
