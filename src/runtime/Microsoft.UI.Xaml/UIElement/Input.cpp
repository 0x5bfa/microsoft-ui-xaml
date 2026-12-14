// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/InputManager/InputManager.mux.h"
#include "runtime/Microsoft.UI.Xaml/PopupHost/PopupHost.h"
#include "runtime/Microsoft.UI.Xaml.Input/AccessKeyManager/AccessKeys.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/CharacterReceivedRoutedEventArgs/CharacterReceivedRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyRoutedEventArgs/KeyRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEvent/RoutedEvent.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/winrt/Host.h"
#include "Bubbling.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusManager/FocusNavigation.h"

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
    void tab_stops(Visual const& item, Visual const& current, Visuals& stops, std::set<Visual>& visited)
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
        auto scope = overlays.empty() ? popups::scope(*this) : overlays.back().presenter.as<Visual>();
        if (!scope) scope = engaged_control(focused.get());
        bool cycle = bool(scope);
        if (!scope) scope = root.Content();
        auto current = entering ? Visual{ nullptr } : focused.get();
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
        auto direction = reverse ? xaml::Input::FocusNavigationDirection::Previous : xaml::Input::FocusNavigationDirection::Next;
        if (it != stops.end()) return focus(*it, xaml::FocusState::Keyboard, direction);
        if (current) focus_missing(current, direction);
        return false;
    }

    bool Host::key(Key value, bool down, winrt::Windows::UI::Core::CorePhysicalKeyStatus status)
    {
        if (!root || closing) return false;
        using Last = xaml::Input::LastInputDeviceType;
        if (down) xaml::Input::implementation::InputManager::record(
            value >= Key::GamepadA && value <= Key::GamepadRightThumbstickLeft ? Last::GamepadOrRemote : Last::Keyboard);
        auto inputRoot = root;
        auto flyout = overlays.empty() ? nullptr : overlays.back().flyout;
        auto initialFocus = focused.get();
        auto target = initialFocus;
        if (!target) target = flyout ? overlays.back().presenter.as<Visual>() : popups::scope(*this);
        if (!target) target = inputRoot.Content();
        if (!target) return false;
        auto modifiers = down ? accelerators::current_modifiers() : Modifiers::None;
        if (status.IsMenuKeyDown) modifiers |= Modifiers::Menu;
        if (access::key(inputRoot, value, down, modifiers)) return true;
        if (down && (value == Key::Application || (value == Key::F10 && (modifiers & Modifiers::Shift) != Modifiers::None)) &&
            context(target)) return true;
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
        bool keepTextInput{};
        if (!closing && root == inputRoot && target.XamlRoot() == inputRoot)
        {
            bubble(target, [&](Node& node)
            {
                // Each node gets its accelerator opportunity before its class
                // KeyDown handler. Handled events still reach handledEventsToo.
                if (down && !event.Handled())
                {
                    auto result = accelerators::process(node.self(), value, modifiers);
                    if (result.handled) event.Handled(true);
                    keepTextInput |= result.keepTextInput;
                }
                node.dispatch_key(event, down, false);
            });
        }
        if (!down || event.Handled() || keepTextInput) return event.Handled() && !keepTextInput;
        if (closing || root != inputRoot) return false;
        if (flyout && !overlays.empty() && overlays.back().flyout == flyout)
        {
            if (value == Key::Escape)
            {
                flyout.Hide();
                return true;
            }
            if (value == Key::Enter && get_self<xaml::Controls::Primitives::implementation::FlyoutBase>(flyout)->confirm())
                return true;
        }
        if (!flyout && overlays.empty() && popups::key(*this, value, modifiers)) return true;
        if (!flyout && value == Key::GamepadA)
        {
            if (auto item = target.try_as<xaml::Controls::Control>(); item && item.IsFocusEngagementEnabled() && !item.IsFocusEngaged())
            {
                item.IsFocusEngaged(true);
                return true;
            }
        }
        if (!flyout && (value == Key::GamepadB || value == Key::Escape))
        {
            if (auto item = engaged_control(focused.get()))
            {
                item.RemoveFocusEngagement();
                item.Focus(xaml::FocusState::Keyboard);
                return true;
            }
        }
        if (value == Key::Tab && focused.get() == initialFocus &&
            (modifiers & (Modifiers::Control | Modifiers::Menu)) == Modifiers::None)
            return navigate((modifiers & Modifiers::Shift) != Modifiers::None);
        return !closing && root == inputRoot && accelerators::global(inputRoot, value, modifiers);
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

    bool Host::focus(Visual value, xaml::FocusState state, xaml::Input::FocusNavigationDirection direction)
    {
        if (value && (!root || value.XamlRoot() != root || !popups::allows_focus(*this, value) || !Node::node(value).enabled() ||
            value.Visibility() != xaml::Visibility::Visible)) return false;
        // Each island remembers its logical target while a different input site
        // has keyboard focus. Window activation is a separate notification.
        auto old = focused.get();
        auto controller = composition && root ? input::InputFocusController::GetForIsland(root.ContentIsland()) :
            input::InputFocusController{ nullptr };
        bool active = !controller || controller.HasFocus();
        if (old == value && (!value || active)) return true;
        guid correlation{};
        check_hresult(CoCreateGuid(reinterpret_cast<GUID*>(&correlation)));
        if (old != value && !closing)
        {
            if (focusChanging) return false;
            focusChanging = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ focusChanging };
            if (!focus_request(*this, old, value, state, direction, correlation)) return false;
        }
        if (auto item = engaged_control(old); item && item != engaged_control(value) && overlays.empty())
            item.RemoveFocusEngagement();
        focused = value;
        if (old && old != value) Node::node(old).set_focus(xaml::FocusState::Unfocused, active, correlation);
        if (!value || focused.get() != value) return !value;
        auto& target = Node::node(value);
        target.set_focus(state, active, correlation);
        if (!active && focused.get() == value)
        {
            if (!controller.TrySetFocus())
            {
                if (focused.get() == value) focus(nullptr, xaml::FocusState::Unfocused);
                return false;
            }
            if (focused.get() == value) target.notify_focus(true, correlation);
        }
        if (value != old && focused.get() == value)
            xaml::implementation::ElementSoundPlayer::request(xaml::ElementSoundKind::Focus, value);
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

    void UIElement::set_focus(Xaml::FocusState state, bool notify, guid correlation)
    {
        update(FocusStateDescriptor, Source::Inherited, box_value(state));
        if (notify) notify_focus(state != Xaml::FocusState::Unfocused, correlation);
    }

    void UIElement::notify_focus(bool got, guid correlation)
    {
        if (got && peer.get()) peer.get().RaiseAutomationEvent(Automation::Peers::AutomationEvents::AutomationFocusChanged);
        auto args = make_self<RoutedEventArgs>();
        args->original.set(self());
        auto value = args.as<Xaml::RoutedEventArgs>();
        auto dispatch = [source = self(), value, got, correlation]
        {
            mux::runtime::bubble(source, [&](UIElement& target)
            {
                if (got) target.dispatch_GotFocus(value);
                else target.dispatch_LostFocus(value);
            });
            mux::runtime::focus_changed(source, got, correlation);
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

    mux::runtime::accelerators::List UIElement::KeyboardAccelerators()
    {
        tracking.check_thread();
        return mux::runtime::accelerators::collection(self());
    }

    void UIElement::TryInvokeKeyboardAccelerator(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        tracking.check_thread();
        mux::runtime::accelerators::try_invoke(self(), args);
    }

    void UIElement::OnKeyboardAcceleratorInvoked(Input::KeyboardAcceleratorInvokedEventArgs const& args)
    {
        tracking.check_thread();
        if (!args) throw hresult_invalid_argument();
        // Leave Handled unchanged so the accelerator can invoke the automation peer.
    }

    void UIElement::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        tracking.check_thread();
        if (!args) throw hresult_invalid_argument();
        mux::runtime::accelerators::on_process(self(), args);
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
