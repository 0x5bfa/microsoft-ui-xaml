// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.types.g.h"

namespace mux::runtime
{
    using namespace winrt;
    using Node = xaml::implementation::UIElement;

    static Visuals route(Visual source)
    {
        Visuals path;
        for (; source; source = Node::node(source).parent.get()) path.push_back(source);
        return path;
    }

    void Host::key(Key value, bool down)
    {
        auto target = focused.get();
        if (!target || !root) return;
        auto args = make_self<xaml::Input::implementation::KeyRoutedEventArgs>();
        args->original.set(target);
        args->key = value;
        args->status.IsKeyReleased = !down;
        auto event = args.as<xaml::Input::KeyRoutedEventArgs>();
        auto path = route(target);
        for (auto it = path.rbegin(); it != path.rend(); ++it) Node::node(*it).dispatch_key(event, down, true);
        for (auto& node : path) Node::node(node).dispatch_key(event, down, false);
    }

    static void send_pointer(Visual const& target, PointerAction action, xaml::Input::Pointer const& mouse)
    {
        if (!target) return;
        auto args = make_self<xaml::Input::implementation::PointerRoutedEventArgs>();
        args->original.set(target);
        args->pointer = mouse;
        auto event = args.as<xaml::Input::PointerRoutedEventArgs>();
        for (auto& element : route(target)) Node::node(element).dispatch_pointer(event, action);
    }

    void Host::capture(Visual const& value)
    {
        if (captured.get() == value) return;
        release_capture();
        captured = value;
        auto list = single_threaded_vector<xaml::Input::Pointer>();
        list.Append(mouse);
        Node::node(value).update(Node::PointerCapturesDescriptor, Node::Source::Inherited, list.GetView());
    }

    void Host::release_capture()
    {
        if (auto previous = captured.get())
        {
            captured = {};
            Node::node(previous).update(Node::PointerCapturesDescriptor, Node::Source::Inherited, std::nullopt);
            send_pointer(previous, PointerAction::Lost, mouse);
        }
    }

    void Host::pointer(PointerAction action, float x, float y)
    {
        if (!root || !root.Content()) return;
        if (dirty) render();
        if (!root || !root.Content()) return;
        if (!mouse) mouse = make<xaml::Input::implementation::Pointer>();
        auto target = Node::node(root.Content()).hit(x, y);
        if (action == PointerAction::Down) pressed = target;
        if (action == PointerAction::Down || action == PointerAction::Up || action == PointerAction::Cancel)
            get_self<xaml::Input::implementation::Pointer>(mouse)->down = action == PointerAction::Down;
        if (auto old = over.get(); old != target)
        {
            over = target;
            send_pointer(old, PointerAction::Exit, mouse);
            send_pointer(target, PointerAction::Enter, mouse);
        }
        auto capture = captured.get();
        if (action != PointerAction::Lost) send_pointer(capture ? capture : target, action, mouse);
        if (action == PointerAction::Up || action == PointerAction::Cancel || action == PointerAction::Lost)
        {
            auto start = pressed.get();
            pressed = {};
            release_capture();
            if (action == PointerAction::Up && target && root && start == target &&
                target.XamlRoot() == root && target.IsTapEnabled())
            {
                auto args = make_self<xaml::Input::implementation::TappedRoutedEventArgs>();
                args->original.set(target);
                args->point = { x, y };
                auto value = args.as<xaml::Input::TappedRoutedEventArgs>();
                for (auto& item : route(target))
                {
                    auto& node = Node::node(item);
                    if (!value.Handled()) node.on_tapped(value);
                    node.raise<xaml::Input::TappedEventHandler>(L"Microsoft.UI.Xaml.UIElement.Tapped", item, value);
                }
            }
        }
    }

    bool Host::focus(Visual const& value, xaml::FocusState state)
    {
        if (value && (!root || value.XamlRoot() != root || !Node::node(value).enabled() ||
            value.Visibility() != xaml::Visibility::Visible)) return false;
        auto old = focused.get();
        if (old == value) return true;
        focused = value;
        if (old) Node::node(old).set_focus(xaml::FocusState::Unfocused);
        if (value && focused.get() == value) Node::node(value).set_focus(state);
        return true;
    }

    void Host::leaving(Visual const& value)
    {
        if (focused.get() == value) focus(nullptr, xaml::FocusState::Unfocused);
        if (pressed.get() == value) pressed = {};
        if (captured.get() == value) release_capture();
        if (over.get() == value)
        {
            over = {};
            send_pointer(value, PointerAction::Exit, mouse);
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool UIElement::CapturePointer(Input::Pointer const& value)
    {
        auto owner = host();
        if (!value || !owner || owner->mouse != value || !value.IsInContact()) return false;
        owner->capture(self());
        return true;
    }
    void UIElement::ReleasePointerCapture(Input::Pointer const& value)
    {
        if (host() && host()->mouse == value) ReleasePointerCaptures();
    }
    void UIElement::ReleasePointerCaptures()
    {
        if (host() && host()->captured.get() == self()) host()->release_capture();
    }

    bool UIElement::Focus(Xaml::FocusState const& state)
    {
        return host() && state != Xaml::FocusState::Unfocused && host()->focus(self(), state);
    }

    void UIElement::set_focus(Xaml::FocusState state)
    {
        update(FocusStateDescriptor, Source::Inherited, box_value(state));
        bool got = state != Xaml::FocusState::Unfocused;
        if (got && peer.get()) peer.get().RaiseAutomationEvent(Automation::Peers::AutomationEvents::AutomationFocusChanged);
        auto args = make_self<RoutedEventArgs>();
        args->original.set(self());
        auto value = args.as<Xaml::RoutedEventArgs>();
        for (auto& item : mux::runtime::route(self()))
        {
            auto& target = node(item);
            target.on_focus(value, got);
            target.raise<Xaml::RoutedEventHandler>(got ? L"Microsoft.UI.Xaml.UIElement.GotFocus" :
                L"Microsoft.UI.Xaml.UIElement.LostFocus", item, value);
        }
    }

    Xaml::RoutedEvent UIElement::event_id(std::wstring_view name)
    {
        static std::mutex mutex;
        static std::map<std::wstring_view, Xaml::RoutedEvent> events;
        std::scoped_lock lock(mutex);
        if (auto entry = events.find(name); entry != events.end()) return entry->second;
        return events.emplace(name, make<RoutedEvent>(name)).first->second;
    }

    void UIElement::AddHandler(Xaml::RoutedEvent const& id, Object const& handler, bool too)
    {
        if (!id || !handler) throw hresult_invalid_argument();
        auto name = get_self<RoutedEvent>(id)->name;
        event_token token;
        if (name.find(L"Pointer") != name.npos) token = AddEvent(name, handler.as<Input::PointerEventHandler>(), too);
        else if (name.ends_with(L"Tapped")) token = AddEvent(name, handler.as<Input::TappedEventHandler>(), too);
        else token = AddEvent(name, handler.as<Input::KeyEventHandler>(), too);
        handlers.emplace(token.value, std::pair{ name, get_abi(handler) });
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
            L"Microsoft.UI.Xaml.UIElement.PointerCaptureLost"
        };
        raise<Input::PointerEventHandler>(names[int(action)], self(), e);
    }
}
