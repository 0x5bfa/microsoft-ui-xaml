// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusManager/FocusManager.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusManager/FocusNavigation.h"
#include "runtime/Microsoft.UI.Xaml/PopupHost/PopupHost.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace mux::runtime
{
    namespace
    {
        using Node = xaml::implementation::UIElement;
        using Manager = xaml::Input::implementation::FocusManager;
        using Direction = xaml::Input::FocusNavigationDirection;
        using State = xaml::FocusState;
        // An explicit removal can fall back to clearing focus. Do not offer its
        // replacement a second time when that clear comes through focus_request.
        thread_local Host* restoring{};

        bool contains(Visual const& ancestor, Visual item)
        {
            while (item && item != ancestor) item = Node::node(item).visual_parent();
            return !!item;
        }

        // A collapsed or disabled branch is already missing from tab_stops.
        // Keep its position in the ordered siblings until the successor is known.
        struct RemovalOrder
        {
            Visuals items;
            std::set<Visual> visited;
            std::optional<size_t> position;

            void collect(Visual const& item, Visual const& leaving, Visual const& current)
            {
                if (!item) return;
                if (item == leaving)
                {
                    position = items.size();
                    return;
                }
                if (!contains(item, leaving))
                {
                    tab_stops(item, current, items, visited);
                    return;
                }
                if (!visited.insert(item).second || !Node::node(item).enabled() ||
                    item.Visibility() != xaml::Visibility::Visible) return;
                if (item.IsTabStop()) items.push_back(item);
                auto range = Node::node(item).tab_children();
                if (!range) return;
                Visuals children;
                for (auto const& child : range)
                    if (auto visual = child.try_as<Visual>()) children.push_back(visual);
                std::stable_sort(children.begin(), children.end(), [](Visual const& a, Visual const& b)
                {
                    return a.TabIndex() < b.TabIndex();
                });
                for (auto const& child : children) collect(child, leaving, current);
                if (item.TabFocusNavigation() == xaml::Input::KeyboardNavigationMode::Once && position)
                    position = items.size();
            }
        };

        bool eligible(Host& host, Visual const& item, Visual const& leaving)
        {
            if (!item || item.XamlRoot() != host.root || contains(leaving, item) || !popups::allows_focus(host, item))
                return false;
            for (auto parent = item; parent; parent = Node::node(parent).visual_parent())
                if (!Node::node(parent).enabled() || parent.Visibility() != xaml::Visibility::Visible) return false;
            return true;
        }

        Visual successor(Host& host, Visual const& leaving, Visual const& current)
        {
            auto scope = host.overlays.empty() ? popups::scope(host) : host.overlays.back().presenter.as<Visual>();
            if (!scope) scope = engaged_control(current);
            if (!scope || contains(leaving, scope)) scope = host.root.Content();
            for (auto parent = Node::node(leaving).visual_parent(); parent; parent = Node::node(parent).visual_parent())
            {
                if (parent.TabFocusNavigation() == xaml::Input::KeyboardNavigationMode::Cycle)
                {
                    scope = parent;
                    break;
                }
                if (parent == scope) break;
            }

            RemovalOrder order;
            order.collect(scope, leaving, current);
            for (size_t i = 0; i < order.items.size(); ++i)
            {
                auto& candidate = order.items[(i + order.position.value_or(0)) % order.items.size()];
                if (eligible(host, candidate, leaving)) return candidate;
            }
            return nullptr;
        }

        xaml::DependencyObject propose(Host& host, Visual const& leaving, Visual const& old, State& state)
        {
            auto root = host.root;
            state = old.FocusState();
            auto proposed = successor(host, leaving, old);
            auto replacement = Manager::removed(old, proposed);
            if (host.root != root || host.closing || host.focused.get() != old) return nullptr;
            auto next = Manager::focus_visual(replacement);
            if (!eligible(host, next, leaving)) return nullptr;
            auto fe = next.try_as<xaml::FrameworkElement>();
            if (state == State::Unfocused || (state == State::Pointer && fe && !fe.AllowFocusOnInteraction()))
                state = State::Programmatic;
            return replacement;
        }
    }

    bool focus_target(Host& host, Visual target, State state, Direction direction, bool requestActivation)
    {
        if (!target || !host.root || host.closing || host.focusChanging) return false;
        if (requestActivation || !host.composition ||
            input::InputFocusController::GetForIsland(host.root.ContentIsland()).HasFocus())
            return host.focus(target, state, direction);

        // Update logical focus in an inactive island without stealing keyboard
        // focus from another window. Activation will deliver GotFocus later.
        if (!eligible(host, target, nullptr)) return false;
        auto old = host.focused.get();
        if (old == target) return true;
        winrt::guid correlation{};
        winrt::check_hresult(CoCreateGuid(reinterpret_cast<GUID*>(&correlation)));
        host.focusChanging = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ host.focusChanging };
        if (!focus_request(host, old, target, state, direction, correlation)) return false;
        if (auto control = engaged_control(old); control && control != engaged_control(target) && host.overlays.empty())
            control.RemoveFocusEngagement();
        host.focused = target;
        if (old) Node::node(old).set_focus(State::Unfocused, false, correlation);
        if (host.focused.get() != target) return false;
        Node::node(target).set_focus(state, false, correlation);
        return host.focused.get() == target;
    }

    bool retarget_removal(Host& host, Visual const& old, Visual& target, State& state)
    {
        if (restoring == &host || !host.root || host.closing || !host.root.Content()) return false;

        // Host::leaving clears focus before disconnecting the element. A removed
        // child retains its parent link until orphan() returns, but the parent's
        // children already reflect the edit. A regular activation loss has no
        // broken link and must leave the requested clear intact.
        Visual leaving{ nullptr };
        for (auto item = old; item; item = Node::node(item).visual_parent())
        {
            auto parent = Node::node(item).visual_parent();
            if (parent)
            {
                auto children = Node::node(parent).children();
                if (parent.XamlRoot() != host.root || std::find(children.begin(), children.end(), item) == children.end())
                {
                    leaving = item;
                    continue;
                }
            }
            if (item.Visibility() != xaml::Visibility::Visible) leaving = item;
            else if (auto control = item.try_as<xaml::Controls::Control>(); control && !control.IsEnabled())
            {
                if (!control.AllowFocusWhenDisabled()) leaving = item;
                else if (item == old) target = old;
            }
        }
        if (!leaving) return !!target;
        auto replacement = propose(host, leaving, old, state);
        target = Manager::focus_visual(replacement);
        return true;
    }

    void focus_removed(Host& host, Visual const& subtree)
    {
        auto old = host.focused.get();
        if (!old || !subtree || !contains(subtree, old)) return;
        // Host::content clears the root before disconnecting a whole tree.
        if (!host.root || host.closing || !host.root.Content())
        {
            host.focus(nullptr, State::Unfocused);
            return;
        }
        if (auto control = subtree.try_as<xaml::Controls::Control>();
            control && !control.IsEnabled() && control.AllowFocusWhenDisabled() &&
            control.Visibility() == xaml::Visibility::Visible)
        {
            auto parent = Node::node(subtree).visual_parent();
            if (parent)
            {
                auto children = Node::node(parent).children();
                if (std::find(children.begin(), children.end(), subtree) != children.end()) return;
            }
            else if (subtree == host.root.Content()) return;
        }
        if (host.focusChanging || restoring == &host) return;
        struct Reset { Host* prior; ~Reset() { restoring = prior; } } reset{ std::exchange(restoring, &host) };
        State state{};
        if (auto replacement = propose(host, subtree, old, state))
        {
            bool activate = subtree.Visibility() == xaml::Visibility::Visible;
            if (Manager::set_focused(replacement, state, false, false, Direction::Next, activate)) return;
        }
        if (host.focused.get() == old) host.focus(nullptr, State::Unfocused);
    }
}
