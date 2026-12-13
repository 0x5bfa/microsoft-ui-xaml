// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/UIElement/Manipulation.h"
#include "runtime/UIElement/ManipulationGesture.h"
#include "runtime/UIElement/UIElement.mux.h"

namespace mux::runtime
{
    using namespace winrt;
    struct ManipulationState
    {
        std::shared_ptr<ManipulationGesture> custom, direct;
        bool scrollPort{};
    };

    namespace
    {
        using Node = xaml::implementation::UIElement;
        using Device = input::PointerDeviceType;
        using Mode = xaml::Input::ManipulationModes;
        using Gesture = ManipulationGesture;

        // The static TryStartDirectManipulation entry point has no element or
        // host argument. Keep only weak links to the active contact on this STA.
        struct Contact
        {
            std::weak_ptr<PointerState> pointer;
            weak_ref<Visual> pressed, scroller;
            weak_ref<Pointer> down;
            std::weak_ptr<Gesture> custom, direct;
            bool redirected{}, canceled{};
        };
        using Connection = std::shared_ptr<Contact>;
        thread_local std::vector<Connection> contacts;

        std::shared_ptr<ManipulationState> storage(Visual const& element)
        {
            auto& value = Node::node(element).manipulations;
            if (!value) value = std::make_shared<ManipulationState>();
            return value;
        }

        template<class Element>
        void initialize_mode(Element& node)
        {
            // The inherited slot is below styles, templates and local values.
            // A host projection without a typed default would otherwise treat
            // a missing mode as an explicit opt-out (None) on every ancestor.
            if constexpr (!requires { Element::DefaultManipulationMode(); })
                if (node.ManipulationMode() == Mode::None)
                    node.initialize(Element::ManipulationModeDescriptor, box_value(Mode::System));
        }

        std::shared_ptr<Gesture> join(Visual const& element, Mode mode, bool system, Device device)
        {
            auto state = storage(element);
            auto& slot = system ? state->direct : state->custom;
            auto previous = slot;
            if (previous && !previous->finished)
            {
                if (!previous->sample.inertial && previous->sample.device == device) return previous;
                previous->finish();
                if (slot != previous) return slot ? slot : previous;
            }
            auto gesture = std::make_shared<Gesture>();
            gesture->target = element;
            gesture->mode = mode;
            gesture->system = system;
            gesture->sample.device = device;
            slot = gesture;
            return gesture;
        }

        bool redirect(Connection const& contact, PointerState& pointer, bool requested)
        {
            auto source = contact->pressed.get();
            if (!source || !pointer.pointer.IsInContact() || pointer.samples.empty()) return false;
            auto device = pointer.pointer.PointerDeviceType();
            if (device != Device::Touch && device != Device::Pen) return false;
            if (contact->redirected) return true;
            if (auto gesture = contact->direct.lock(); gesture && !gesture->finished) return true;
            if (!requested && (contact->canceled || pointer.right ||
                pointer.captured.get().try_as<xaml::Controls::Primitives::Thumb>())) return false;
            auto site = Node::node(source).host();
            if (!site) return false;
            for (auto const& item : route(source))
            {
                auto modes = DirectManipulation::modes(item, device);
                if (modes == Mode::None) continue;
                contact->canceled = false;
                contact->scroller = item;
                if (site->connection && site->composition)
                {
                    contact->redirected = DirectManipulation::redirect(item, pointer.samples.front());
                    if (!contact->redirected) contact->scroller = {};
                    return contact->redirected;
                }
                auto gesture = join(item, modes, true, device);
                contact->direct = gesture;
                gesture->feed(PointerAction::Down, pointer, false);
                return !gesture->finished;
            }
            return false;
        }

        bool try_start(Pointer const& value)
        {
            if (!value || (value.PointerDeviceType() != Device::Touch && value.PointerDeviceType() != Device::Pen))
                throw hresult_invalid_argument();
            if (!value.IsInContact()) return false;
            for (auto const& entry : contacts)
            {
                auto pointer = entry->pointer.lock();
                if (!pointer || (pointer->pointer != value && entry->down.get() != value)) continue;
                auto contact = entry;
                return redirect(contact, *pointer, true);
            }
            return false;
        }

        bool cancel(Visual const& element)
        {
            bool handled{};
            auto snapshot = contacts;
            for (auto const& item : route(element))
            {
                bool pending{};
                for (auto const& contact : snapshot)
                {
                    auto pressed = contact->pressed.get();
                    if (!pressed) continue;
                    // Cancellation during PointerPressed also suppresses the
                    // automatic redirect that would otherwise follow bubbling.
                    if (contact->scroller.get() != item) continue;
                    handled = true;
                    contact->canceled = true;
                    contact->scroller = {};
                    pending |= std::exchange(contact->redirected, false);
                    contact->direct.reset();
                }
                auto state = Node::node(item).manipulations;
                auto gesture = state ? state->direct : nullptr;
                if (gesture && !gesture->finished)
                {
                    gesture->finish();
                    handled = true;
                }
                else handled |= DirectManipulation::cancel(item, pending);
            }
            return handled;
        }
    }

    void manipulation_pressed(Host& host, PointerState& state)
    {
        auto found = host.pointers.find(state.pointer.PointerId());
        if (found == host.pointers.end() || found->second.get() != &state) return;
        std::erase_if(contacts, [&](auto& entry)
        {
            auto pointer = entry->pointer.lock();
            return !pointer || pointer.get() == &state || !entry->pressed.get();
        });
        auto source = state.pressed.get();
        if (!source) return;
        auto contact = std::make_shared<Contact>();
        auto device = state.pointer.PointerDeviceType();
        for (auto const& item : route(source))
        {
            initialize_mode(Node::node(item));
            if (!contact->scroller.get() && DirectManipulation::modes(item, device) != Mode::None)
                contact->scroller = item;
        }
        contact->pressed = source;
        contact->pointer = found->second;
        contact->down = state.pointer;
        contacts.push_back(contact);
    }

    bool manipulation_pointer(Host& host, PointerAction action, PointerState& state)
    {
        if (action == PointerAction::Wheel || action == PointerAction::Enter || action == PointerAction::Exit) return false;
        auto it = std::find_if(contacts.begin(), contacts.end(),
            [&](auto& item) { return item->pointer.lock().get() == &state; });
        if (it == contacts.end()) return false;
        auto contact = *it;
        if (action == PointerAction::Up || action == PointerAction::Cancel || action == PointerAction::Lost)
            contacts.erase(it);
        auto source = contact->pressed.get();
        if (!source || !host.root || source.XamlRoot() != host.root) return false;

        bool handled{};
        if (action == PointerAction::Down)
        {
            auto mode = Mode::System;
            for (auto const& element : route(source))
            {
                mode = element.ManipulationMode();
                if (mode == Mode::System) continue;
                if ((mode & Mode::All) != Mode::None)
                {
                    auto gesture = join(element, mode, false, state.pointer.PointerDeviceType());
                    contact->custom = gesture;
                    handled |= gesture->feed(action, state, bool(host.connection));
                    mode = gesture->mode;
                }
                break;
            }
            if (!contact->redirected && contact->direct.expired())
            {
                contact->scroller = {};
                if ((mode & Mode::System) != Mode::None && source.XamlRoot() == host.root)
                    redirect(contact, state, false);
            }
        }
        else
        {
            if (auto gesture = contact->custom.lock()) handled |= gesture->feed(action, state, bool(host.connection));
            if (auto gesture = contact->direct.lock())
            {
                auto started = gesture->started;
                handled |= gesture->feed(action, state, false);
                // A drag takes the press away from a child button. The platform
                // performs the same capture transfer when redirecting an island.
                if (!started && gesture->started && action == PointerAction::Move)
                    if (auto captured = state.captured.get(); captured && captured != contact->scroller.get())
                        host.release_capture(captured, state.pointer);
            }
            if (action == PointerAction::Cancel && contact->redirected)
                if (auto scroller = contact->scroller.get()) handled |= DirectManipulation::cancel(scroller, true);
        }
        return handled;
    }

    void manipulation_leaving(Visual const& element)
    {
        auto state = Node::node(element).manipulations;
        if (state)
        {
            if (auto gesture = std::exchange(state->custom, {})) gesture->abandon();
            if (auto gesture = std::exchange(state->direct, {})) gesture->finish();
        }
        auto snapshot = contacts;
        for (auto const& contact : snapshot)
        {
            if (contact->pressed.get() == element || contact->scroller.get() == element)
            {
                std::erase(contacts, contact);
                if (auto gesture = contact->custom.lock()) gesture->finish();
                if (auto gesture = contact->direct.lock()) gesture->finish();
            }
        }
    }

    bool is_scroll_port(Visual const& element)
    {
        if (!element) return false;
        auto state = Node::node(element).manipulations;
        return state && state->scrollPort;
    }

    void observe_scroll_port(Visual const&);

    void register_scroll_port(Visual const& element)
    {
        if (!element) throw hresult_invalid_argument();
        auto& node = Node::node(element);
        node.tracking.check_thread();
        auto state = storage(element);
        if (state->scrollPort) return;
        observe_scroll_port(element);
        state->scrollPort = true;
        node.InvalidateArrange();
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool UIElement::TryStartDirectManipulation(Input::Pointer const& value)
    {
        return mux::runtime::try_start(value);
    }

    bool UIElement::CancelDirectManipulations()
    {
        tracking.check_thread();
        return mux::runtime::cancel(self());
    }

    void UIElement::RegisterAsScrollPort(Xaml::UIElement const& element)
    {
        mux::runtime::register_scroll_port(element);
    }
}
