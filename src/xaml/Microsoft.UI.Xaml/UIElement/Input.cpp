// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Input/InputManager/InputManager.h"
#include "xaml/Microsoft.UI.Xaml/PopupHost/PopupHost.h"
#include "xaml/Microsoft.UI.Xaml.Input/AccessKeyManager/AccessKeys.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.h"
#include "xaml/Microsoft.UI.Xaml.Input/CharacterReceivedRoutedEventArgs/CharacterReceivedRoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "xaml/Microsoft.UI.Xaml.Input/KeyRoutedEventArgs/KeyRoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEvent/RoutedEvent.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/hosting/Host.h"
#include "Bubbling.h"
#include "xaml/Microsoft.UI.Xaml.Input/FocusManager/FocusNavigation.h"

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
#define WINUI_XAML_FROM_INPUT
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.cpp"
#undef WINUI_XAML_FROM_INPUT
}
