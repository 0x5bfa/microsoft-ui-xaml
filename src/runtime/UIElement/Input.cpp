// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/FlyoutBase/FlyoutBase.mux.h"
#include "runtime/CharacterReceivedRoutedEventArgs/CharacterReceivedRoutedEventArgs.mux.h"
#include "runtime/KeyRoutedEventArgs/KeyRoutedEventArgs.mux.h"
#include "runtime/RoutedEvent/RoutedEvent.mux.h"
#include "runtime/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/UIElement/UIElement.mux.h"
#include "runtime/WinRT/Host.h"
#include "Bubbling.h"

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

    // The override supplies a logical child order. Sort siblings stably so
    // canvas stacking and drawing optimizations never affect Tab navigation.
    static void tab_stops(Visual const& item, Visual const& current, Visuals& stops, std::set<Visual>& visited)
    {
        if (!item || !visited.insert(item).second || !Node::node(item).enabled() ||
            item.Visibility() != xaml::Visibility::Visible) return;
        auto start = stops.size();
        if (item.IsTabStop()) stops.push_back(item);
        auto range = Node::node(item).tab_children();
        if (!range) return;
        Visuals children;
        for (auto const& child : range)
            if (auto visual = child.try_as<Visual>()) children.push_back(visual);
        std::stable_sort(children.begin(), children.end(), [](auto const& a, auto const& b)
        {
            return a.TabIndex() < b.TabIndex();
        });
        for (auto& child : children) tab_stops(child, current, stops, visited);
        if (item.TabFocusNavigation() == xaml::Input::KeyboardNavigationMode::Once && stops.size() > start)
        {
            if (std::find(stops.begin() + start, stops.end(), current) != stops.end()) stops[start] = current;
            stops.erase(stops.begin() + start + 1, stops.end());
        }
    }

    bool Host::navigate(bool reverse, bool entering)
    {
        if (!root || closing) return false;
        auto scope = overlays.empty() ? root.Content() : overlays.back().presenter.as<Visual>();
        auto current = entering ? Visual{ nullptr } : focused.get();
        bool cycle = !overlays.empty();
        for (auto item = current; item; item = Node::node(item).visual_parent())
        {
            if (item.TabFocusNavigation() != xaml::Input::KeyboardNavigationMode::Cycle) continue;
            scope = item;
            cycle = true;
            break;
        }
        Visuals stops;
        std::set<Visual> visited;
        tab_stops(scope, current, stops, visited);
        if (reverse) std::reverse(stops.begin(), stops.end());
        auto it = std::find(stops.begin(), stops.end(), current);
        if (it == stops.end()) it = stops.begin();
        else if (++it == stops.end() && cycle) it = stops.begin();
        for (; it != stops.end(); ++it)
            if (focus(*it, xaml::FocusState::Keyboard)) return true;
        return false;
    }

    bool Host::key(Key value, bool down, winrt::Windows::UI::Core::CorePhysicalKeyStatus status)
    {
        if (down && value == Key::Escape && !overlays.empty())
        {
            auto flyout = overlays.back().flyout;
            flyout.Hide();
            return true;
        }
        auto target = focused.get();
        if (!target || !root) return false;
        auto args = make_self<xaml::Input::implementation::KeyRoutedEventArgs>();
        args->original.set(target);
        args->key = value;
        args->status = status;
        args->status.IsKeyReleased = !down;
        auto event = args.as<xaml::Input::KeyRoutedEventArgs>();
        {
            auto path = route(target);
            for (auto it = path.rbegin(); it != path.rend(); ++it) Node::node(*it).dispatch_key(event, down, true);
        }
        if (root && target.XamlRoot() == root)
            bubble(target, [&](Node& node) { node.dispatch_key(event, down, false); });
        if (!event.Handled() && down && value == Key::Enter && !overlays.empty())
        {
            auto flyout = overlays.back().flyout;
            if (get_self<xaml::Controls::Primitives::implementation::FlyoutBase>(flyout)->confirm()) return true;
        }
        if (!event.Handled() && down && value == Key::Tab && focused.get() == target)
            return navigate((GetKeyState(VK_SHIFT) & 0x8000) != 0);
        return event.Handled();
    }

    bool Host::character(char16_t character, winrt::Windows::UI::Core::CorePhysicalKeyStatus status)
    {
        auto target = focused.get();
        if (!target || !root) return false;
        auto args = make_self<xaml::Input::implementation::CharacterReceivedRoutedEventArgs>();
        args->original.set(target);
        args->character = character;
        args->status = status;
        auto event = args.as<xaml::Input::CharacterReceivedRoutedEventArgs>();
        bubble(target, [&](Node& node) { node.dispatch_CharacterReceived(event); });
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
    UIElement::TabChildren UIElement::GetChildrenInTabFocusOrder()
    {
        tracking.check_thread();
        auto list = children();
        if (list.empty()) return nullptr;
        std::vector<Xaml::DependencyObject> items(list.begin(), list.end());
        return single_threaded_vector<Xaml::DependencyObject>(std::move(items));
    }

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
        auto dispatch = [source = self(), value, got]
        {
            mux::runtime::bubble(source, [&](UIElement& target)
            {
                if (got) target.dispatch_GotFocus(value);
                else target.dispatch_LostFocus(value);
            });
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
        if (preview)
        {
            if (down) dispatch_PreviewKeyDown(e);
            else dispatch_PreviewKeyUp(e);
        }
        else if (down) dispatch_KeyDown(e);
        else dispatch_KeyUp(e);
    }

    void UIElement::dispatch_pointer(Input::PointerRoutedEventArgs const& e, PointerAction action)
    {
        switch (action)
        {
        case PointerAction::Enter: dispatch_PointerEntered(e); break;
        case PointerAction::Exit: dispatch_PointerExited(e); break;
        case PointerAction::Down: dispatch_PointerPressed(e); break;
        case PointerAction::Move: dispatch_PointerMoved(e); break;
        case PointerAction::Up: dispatch_PointerReleased(e); break;
        case PointerAction::Cancel: dispatch_PointerCanceled(e); break;
        case PointerAction::Wheel: dispatch_PointerWheelChanged(e); break;
        case PointerAction::Lost: dispatch_PointerCaptureLost(e); break;
        }
    }
}
