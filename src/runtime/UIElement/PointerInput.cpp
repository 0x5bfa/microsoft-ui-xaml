// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/FlyoutBase/FlyoutBase.mux.h"
#include "runtime/Pointer/Pointer.mux.h"
#include "runtime/PointerRoutedEventArgs/PointerRoutedEventArgs.mux.h"
#include "runtime/TappedRoutedEventArgs/TappedRoutedEventArgs.mux.h"
#include "runtime/Transform/Transform.mux.h"
#include "runtime/UIElement/UIElement.mux.h"
#include "runtime/WinRT/Host.h"
#include "Bubbling.h"

namespace mux::runtime
{
    using namespace winrt;
    using Node = xaml::implementation::UIElement;
    using Device = input::PointerDeviceType;
    using Sample = input::PointerPoint;
    using Transform = input::IPointerPointTransform;

    namespace
    {
        struct Relative : implements<Relative, Transform>
        {
            explicit Relative(Affine const& transform) : matrix(transform) {}
            Affine matrix;
            Transform Inverse()
            {
                auto inverse = matrix;
                if (!inverse.Invert()) return nullptr;
                return make<Relative>(inverse);
            }
            bool TryTransform(Point const& value, Point& result)
            {
                auto point = matrix.TransformPoint({ value.X, value.Y });
                result = { point.x, point.y };
                return true;
            }
            bool TryTransformBounds(Rect const& r, Rect& result)
            {
                result = xaml::Media::implementation::Transform::project(matrix).TransformBounds(r);
                return true;
            }
        };

        // Direct HWND hosts construct one sample for each mouse message.
        // Islands retain the platform samples and their complete device properties.
        struct MessagePoint : implements<MessagePoint, input::IPointerPoint, input::IPointerPointProperties>
        {
            uint32_t id{}, frame{};
            Point position{};
            Device device{};
            bool down{};
            int wheel{};
            PointerAction action{};
            uint64_t timestamp{};
            uint32_t FrameId() { return frame; }
            uint32_t PointerId() { return id; }
            uint64_t Timestamp() { return timestamp; }
            Point Position() { return position; }
            bool IsInContact() { return down; }
            Device PointerDeviceType() { return device; }
            input::PointerPointProperties Properties() { return get_strong().as<input::PointerPointProperties>(); }
            Sample GetTransformedPoint(Transform const& transform)
            {
                auto copy = make_self<MessagePoint>();
                if (!transform || !transform.TryTransform(position, copy->position)) throw hresult_invalid_argument();
                copy->id = id;
                copy->device = device;
                copy->frame = frame;
                copy->timestamp = timestamp;
                copy->action = action;
                copy->wheel = wheel;
                copy->down = down;
                return copy.as<Sample>();
            }
            Rect ContactRect() { return { position.X, position.Y, 1, 1 }; }
            bool IsBarrelButtonPressed() { return false; }
            bool IsCanceled() { return action == PointerAction::Cancel; }
            bool IsEraser() { return false; }
            bool IsHorizontalMouseWheel() { return false; }
            bool IsInRange() { return action != PointerAction::Exit; }
            bool IsInverted() { return false; }
            bool IsLeftButtonPressed() { return down; }
            bool IsMiddleButtonPressed() { return false; }
            bool IsPrimary() { return true; }
            bool IsRightButtonPressed() { return false; }
            bool IsXButton1Pressed() { return false; }
            bool IsXButton2Pressed() { return false; }
            int MouseWheelDelta() { return wheel; }
            float Orientation() { return 0; }
            input::PointerUpdateKind PointerUpdateKind()
            {
                using Kind = input::PointerUpdateKind;
                if (action == PointerAction::Down) return Kind::LeftButtonPressed;
                if (action == PointerAction::Up) return Kind::LeftButtonReleased;
                return Kind::Other;
            }
            float Pressure() { return down ? .5f : 0; }
            bool TouchConfidence() { return device == Device::Touch; }
            float Twist() { return 0; }
            float XTilt() { return 0; }
            float YTilt() { return 0; }
        };

        bool send_pointer(Visual const& target, PointerAction action, PointerState const& state)
        {
            if (!target) return false;
            auto args = make_self<xaml::Input::implementation::PointerRoutedEventArgs>();
            args->original.set(target);
            args->pointer = state.pointer;
            args->samples = state.samples;
            args->modifiers = state.modifiers;
            auto event = args.as<xaml::Input::PointerRoutedEventArgs>();
            bubble(target, [&](Node& node) { node.dispatch_pointer(event, action); });
            return event.Handled();
        }
    }

    Sample pointer_point(uint32_t id, Device device, Point position, bool down, PointerAction action, int wheel)
    {
        static thread_local uint32_t frame{};
        auto value = make_self<MessagePoint>();
        value->frame = ++frame;
        value->timestamp = GetTickCount64() * 1000;
        value->position = position;
        value->device = device;
        value->id = id;
        value->down = down;
        value->action = action;
        value->wheel = wheel;
        return value.as<Sample>();
    }

    struct PointerConnection
    {
        using Source = input::InputPointerSource;
        Source source;
        input::InputCursor initialCursor{ nullptr };
        event_token enter{}, exit{}, down{}, move{}, up{}, lost{}, wheel{};
        ~PointerConnection()
        {
            if (enter) source.PointerEntered(enter);
            if (exit) source.PointerExited(exit);
            if (down) source.PointerPressed(down);
            if (move) source.PointerMoved(move);
            if (up) source.PointerReleased(up);
            if (lost) source.PointerCaptureLost(lost);
            if (wheel) source.PointerWheelChanged(wheel);
        }

        PointerConnection(std::weak_ptr<Host> const& owner, winrt::Microsoft::UI::Content::ContentIsland const& island) :
            source(Source::GetForIsland(island))
        {
            if (!source) throw hresult_error(E_FAIL);
            initialCursor = source.Cursor();
            auto dispatch = [owner](PointerAction action)
            {
                return [owner, action](auto const&, input::PointerEventArgs const& args)
                {
                    auto host = owner.lock();
                    if (!host || host->closing) return;
                    auto point = args.CurrentPoint();
                    if (!point) return;
                    auto history = args.GetIntermediatePoints();
                    Points samples;
                    if (history) for (auto const& item : history) samples.push_back(item);
                    if (samples.empty() || samples.front().FrameId() != point.FrameId())
                        samples.insert(samples.begin(), point);
                    auto kind = point.Properties().IsCanceled() ? PointerAction::Cancel : action;
                    if (host->pointer(kind, std::move(samples), args.KeyModifiers())) args.Handled(true);
                };
            };
            enter = source.PointerEntered(dispatch(PointerAction::Enter));
            exit = source.PointerExited(dispatch(PointerAction::Exit));
            down = source.PointerPressed(dispatch(PointerAction::Down));
            move = source.PointerMoved(dispatch(PointerAction::Move));
            up = source.PointerReleased(dispatch(PointerAction::Up));
            lost = source.PointerCaptureLost(dispatch(PointerAction::Lost));
            wheel = source.PointerWheelChanged(dispatch(PointerAction::Wheel));
        }
    };

    void Host::listen(std::weak_ptr<Host> owner, winrt::Microsoft::UI::Content::ContentIsland const& island)
    {
        connection = std::make_shared<PointerConnection>(owner, island);
    }

    void Host::cursor(input::InputCursor const& value)
    {
        if (connection) connection->source.Cursor(value ? value : connection->initialCursor);
    }

    void Host::update_captures(Visual const& value)
    {
        auto list = single_threaded_vector<Pointer>();
        for (auto const& [id, state] : pointers)
            if (state->captured.get() == value) list.Append(state->pointer);
        Node::node(value).update(Node::PointerCapturesDescriptor, Node::Source::Inherited, list.GetView());
    }

    bool Host::capture(Visual const& value, Pointer const& pointer)
    {
        if (!pointer || !root || value.XamlRoot() != root) return false;
        auto found = pointers.find(pointer.PointerId());
        if (found == pointers.end()) return false;
        auto state = found->second;
        if (!state->pointer.IsInContact() || state->pointer != pointer) return false;
        if (auto previous = state->captured.get()) return previous == value;
        state->captured = value;
        if (window && pointer.PointerDeviceType() == Device::Mouse) SetCapture(window);
        update_captures(value);
        return true;
    }

    void Host::release_capture(Visual const& value, Pointer const& pointer)
    {
        if (!value) return;
        auto snapshot = pointers;
        for (auto const& [id, state] : snapshot)
        {
            if ((pointer && pointer.PointerId() != id) || state->captured.get() != value) continue;
            state->captured = {};
            update_captures(value);
            if (state->pointer.PointerDeviceType() == Device::Mouse && window && GetCapture() == window) ReleaseCapture();
            send_pointer(value, PointerAction::Lost, *state);
        }
    }

    void Host::pointer(PointerAction action, float x, float y, int wheel)
    {
        auto it = pointers.find(1);
        bool down = action == PointerAction::Down || ((action == PointerAction::Move || action == PointerAction::Wheel) &&
            it != pointers.end() && it->second->pointer.IsInContact());
        pointer(action, { pointer_point(1, Device::Mouse, { x, y }, down, action, wheel) });
    }

    bool Host::pointer(PointerAction action, Points samples, Modifiers keys)
    {
        if (!root || !root.Content() || closing || samples.empty()) return false;
        if (dirty) render();
        if (!root || !root.Content()) return false;
        auto point = samples.front();
        auto id = point.PointerId();
        auto position = point.Position();
        auto state = pointers[id];
        if (!state)
        {
            if (action == PointerAction::Lost) { pointers.erase(id); return false; }
            state = pointers[id] = std::make_shared<PointerState>();
        }
        if (action == PointerAction::Lost && !state->captured.get()) return false;
        for (auto const& sample : samples)
            if (sample.PointerId() != id) throw hresult_invalid_argument();
        state->pointer = make<xaml::Input::implementation::Pointer>(point);
        state->modifiers = keys;
        state->samples = std::move(samples);
        auto scope = overlays.empty() ? root.Content() : overlays.back().presenter.as<Visual>();
        auto target = action == PointerAction::Exit ? Visual{ nullptr } : Node::node(scope).hit(position.X, position.Y);
        if (!target && !overlays.empty() && action == PointerAction::Down)
        {
            auto flyout = overlays.back().flyout;
            flyout.Hide();
            return true;
        }
        if (action == PointerAction::Down) state->pressed = target;
        bool handled{};
        if (auto old = state->over.get(); old != target && action != PointerAction::Lost)
        {
            state->over = target;
            handled = send_pointer(old, PointerAction::Exit, *state);
            if (!root) return handled;
            if (connection && point.PointerDeviceType() == Device::Mouse)
            {
                input::InputCursor next{ nullptr };
                for (auto& item : route(target)) if ((next = Node::node(item).ProtectedCursor())) break;
                cursor(next);
            }
            handled |= send_pointer(target, PointerAction::Enter, *state);
        }
        if (!root || action == PointerAction::Enter || action == PointerAction::Exit) return handled;
        auto captured = state->captured.get();
        if (action != PointerAction::Lost)
            handled = send_pointer(captured ? captured : target, action, *state);
        if (action == PointerAction::Up || action == PointerAction::Cancel || action == PointerAction::Lost)
        {
            auto start = state->pressed.get();
            state->pressed = {};
            release_capture(state->captured.get(), state->pointer);
            if (action == PointerAction::Up && target && root && start == target &&
                target.XamlRoot() == root && target.IsTapEnabled())
            {
                auto args = make_self<xaml::Input::implementation::TappedRoutedEventArgs>();
                args->original.set(target);
                args->point = position;
                args->device = point.PointerDeviceType();
                auto value = args.as<xaml::Input::TappedRoutedEventArgs>();
                bubble(target, [&](Node& node) { node.dispatch_Tapped(value); });
                handled |= value.Handled();
            }
            if (point.PointerDeviceType() == Device::Touch || action == PointerAction::Cancel)
            {
                pointers.erase(id);
                send_pointer(state->over.get(), PointerAction::Exit, *state);
            }
        }
        return handled;
    }

    void Host::leaving(Visual const& value)
    {
        if (!overlays.empty())
        {
            auto snapshot = overlays;
            for (auto const& layer : snapshot)
                if (layer.flyout.Target() == value)
                    get_self<xaml::Controls::Primitives::implementation::FlyoutBase>(layer.flyout)->close(true);
        }
        if (focused.get() == value) focus(nullptr, xaml::FocusState::Unfocused);
        release_capture(value);
        auto snapshot = pointers;
        for (auto const& [id, state] : snapshot)
        {
            if (state->pressed.get() == value) state->pressed = {};
            if (state->over.get() == value)
            {
                state->over = {};
                send_pointer(value, PointerAction::Exit, *state);
            }
        }
    }

    static Sample relative(Sample const& point, Visual const& element)
    {
        if (!element) return point;
        auto inverse = Node::node(element).world_transform();
        if (!inverse.Invert()) throw hresult_invalid_argument();
        return point.GetTransformedPoint(make<Relative>(inverse));
    }
}

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    UI::Input::PointerPoint PointerRoutedEventArgs::GetCurrentPoint(Xaml::UIElement const& element)
    {
        return mux::runtime::relative(samples.front(), element);
    }

    winrt::Windows::Foundation::Collections::IVector<UI::Input::PointerPoint>
        PointerRoutedEventArgs::GetIntermediatePoints(Xaml::UIElement const& element)
    {
        auto result = single_threaded_vector<UI::Input::PointerPoint>();
        for (auto const& sample : samples) result.Append(mux::runtime::relative(sample, element));
        return result;
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    void UIElement::ProtectedCursor(UI::Input::InputCursor const& value)
    {
        cursor = value;
        if (auto owner = host())
            for (auto& [id, state] : owner->pointers)
                if (state->over.get() == self()) owner->cursor(cursor);
    }

    bool UIElement::CapturePointer(Input::Pointer const& value)
    {
        return host() && host()->capture(self(), value);
    }

    void UIElement::ReleasePointerCapture(Input::Pointer const& value)
    {
        if (host() && value) host()->release_capture(self(), value);
    }

    void UIElement::ReleasePointerCaptures()
    {
        if (host()) host()->release_capture(self());
    }
}
