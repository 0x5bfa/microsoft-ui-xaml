// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragConnection.h"
#include "runtime/Microsoft.UI.Xaml.Input/InputManager/InputManager.mux.h"
#include "runtime/Microsoft.UI.Xaml/PopupHost/PopupHost.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/Pointer/Pointer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/PointerRoutedEventArgs/PointerRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/TappedRoutedEventArgs/TappedRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/DoubleTappedRoutedEventArgs/DoubleTappedRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/RightTappedRoutedEventArgs/RightTappedRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/HoldingRoutedEventArgs/HoldingRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/ContextRequestedEventArgs/ContextRequestedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/Transform/Transform.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/winrt/Host.h"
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
            bool down{}, right{};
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
                copy->right = right;
                return copy.as<Sample>();
            }
            Rect ContactRect() { return { position.X, position.Y, 1, 1 }; }
            bool IsBarrelButtonPressed() { return false; }
            bool IsCanceled() { return action == PointerAction::Cancel; }
            bool IsEraser() { return false; }
            bool IsHorizontalMouseWheel() { return false; }
            bool IsInRange() { return action != PointerAction::Exit; }
            bool IsInverted() { return false; }
            bool IsLeftButtonPressed() { return down && !right; }
            bool IsMiddleButtonPressed() { return false; }
            bool IsPrimary() { return true; }
            bool IsRightButtonPressed() { return down && right; }
            bool IsXButton1Pressed() { return false; }
            bool IsXButton2Pressed() { return false; }
            int MouseWheelDelta() { return wheel; }
            float Orientation() { return 0; }
            input::PointerUpdateKind PointerUpdateKind()
            {
                using Kind = input::PointerUpdateKind;
                if (action == PointerAction::Down) return right ? Kind::RightButtonPressed : Kind::LeftButtonPressed;
                if (action == PointerAction::Up) return right ? Kind::RightButtonReleased : Kind::LeftButtonReleased;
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
            args->dismissedFlyout = state.dismissedFlyout;
            args->modifiers = state.modifiers;
            auto event = args.as<xaml::Input::PointerRoutedEventArgs>();
            bubble(target, [&](Node& node) { node.dispatch_pointer(event, action); });
            return event.Handled();
        }
    }

    Sample pointer_point(uint32_t id, Device device, Point position, bool down, PointerAction action, int wheel, bool right)
    {
        static thread_local uint32_t frame{};
        auto value = make_self<MessagePoint>();
        value->frame = ++frame;
        value->timestamp = GetTickCount64() * 1000;
        value->position = position;
        value->device = device;
        value->id = id;
        value->down = down;
        value->right = right;
        value->action = action;
        value->wheel = wheel;
        return value.as<Sample>();
    }

    struct PointerConnection
    {
        using Source = input::InputPointerSource;
        Source source;
        input::InputCursor initialCursor{ nullptr };
        std::shared_ptr<drag::Connection> drops;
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
            drops = drag::listen(owner, island);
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
        bool right = down && action != PointerAction::Down && it != pointers.end() && it->second->right;
        pointer(action, { pointer_point(1, Device::Mouse, { x, y }, down, action, wheel, right) });
    }

    bool Host::context(Visual const& source, std::optional<Point> const& position)
    {
        if (!source || !root || source.XamlRoot() != root) return false;
        auto args = make_self<xaml::Input::implementation::ContextRequestedEventArgs>();
        args->original.set(source);
        args->positioned = position.has_value();
        if (position) args->point = *position;
        using Args = xaml::Input::ContextRequestedEventArgs;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Visual, Args>;
        auto value = args.as<Args>();
        bubble(source, [&](Node& node)
        {
            node.raise<Handler>(L"Microsoft.UI.Xaml.UIElement.ContextRequested", node.self(), value);
            if (value.Handled()) return;
            if (auto flyout = node.ContextFlyout())
                if (auto owner = node.self().try_as<xaml::FrameworkElement>())
                {
                    xaml::Controls::Primitives::FlyoutShowOptions options;
                    if (position) options.Position(args->GetPosition(owner));
                    flyout.ShowAt(owner, options);
                    value.Handled(true);
                }
        });
        return value.Handled();
    }

    static bool hold(Visual const& target, PointerState& pointer, input::HoldingState state)
    {
        auto args = make_self<xaml::Input::implementation::HoldingRoutedEventArgs>();
        args->original.set(target);
        args->state = state;
        args->point = pointer.start;
        args->device = pointer.pointer.PointerDeviceType();
        auto value = args.as<xaml::Input::HoldingRoutedEventArgs>();
        bubble(target, [&](Node& node) { node.dispatch_Holding(value); });
        return value.Handled();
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
        if (action == PointerAction::Down) state->dismissedFlyout = {};
        for (auto const& sample : samples)
            if (sample.PointerId() != id) throw hresult_invalid_argument();
        if (action == PointerAction::Down || action == PointerAction::Wheel || action == PointerAction::Move)
        {
            using Last = xaml::Input::LastInputDeviceType;
            auto device = point.PointerDeviceType();
            xaml::Input::implementation::InputManager::record(device == Device::Pen ? Last::Pen :
                device == Device::Touch ? Last::Touch : Last::Mouse);
        }
        state->pointer = make<xaml::Input::implementation::Pointer>(point);
        state->modifiers = keys;
        state->samples = std::move(samples);
        auto scope = overlays.empty() ? root.Content() : overlays.back().presenter.as<Visual>();
        auto target = action == PointerAction::Exit ? Visual{ nullptr } : Node::node(scope).hit(position.X, position.Y);
        if (overlays.empty() && popups::pointer(*this, action, position, target)) return true;
        if (!target && !overlays.empty())
        {
            auto flyout = overlays.back().flyout;
            if (auto pass = flyout.OverlayInputPassThroughElement().try_as<Visual>(); pass && pass.XamlRoot() == root)
            {
                auto hit = Node::node(root.Content()).hit(position.X, position.Y);
                auto path = route(hit);
                if (std::find(path.begin(), path.end(), pass) != path.end())
                {
                    target = hit;
                    if (action == PointerAction::Down)
                    {
                        auto button = flyout.Target().try_as<xaml::Controls::Button>();
                        if (button && button.Flyout() == flyout && std::find(path.begin(), path.end(), button) != path.end())
                            state->dismissedFlyout = make_weak(flyout);
                        flyout.Hide();
                        if (!root || !target.XamlRoot() || target.XamlRoot() != root) return true;
                    }
                }
            }
            auto mode = get_self<xaml::Controls::Primitives::implementation::FlyoutBase>(flyout)->mode;
            if (!target && (action == PointerAction::Down || (action == PointerAction::Move &&
                mode == xaml::Controls::Primitives::FlyoutShowMode::TransientWithDismissOnPointerMoveAway &&
                (!flyout.Target() || !Node::node(flyout.Target()).hit(position.X, position.Y)))))
            {
                flyout.Hide();
                return true;
            }
        }
        bool handled{};
        if (action == PointerAction::Down)
        {
            state->pressed = target;
            state->start = position;
            auto properties = point.Properties();
            state->right = properties.IsRightButtonPressed() || properties.IsBarrelButtonPressed();
            state->holding = state->holdHandled = state->moved = false;
            if (state->holdTimer) state->holdTimer.Stop();
            if (!state->right && target && target.IsHoldingEnabled() && point.PointerDeviceType() != Device::Mouse)
            {
                auto timer = state->holdTimer = target.DispatcherQueue().CreateTimer();
                timer.IsRepeating(false);
                timer.Interval(std::chrono::milliseconds(800));
                timer.Tick([weak = std::weak_ptr(state)](auto const& sender, auto const&)
                {
                    auto contact = weak.lock();
                    if (!contact || contact->moved || sender != contact->holdTimer) return;
                    auto item = contact->pressed.get();
                    if (!item || !item.XamlRoot()) return;
                    contact->holding = true;
                    contact->holdHandled = hold(item, *contact, input::HoldingState::Started);
                });
                timer.Start();
            }
        }
        else if (action == PointerAction::Move && !state->moved && state->pressed.get() &&
            (std::abs(position.X - state->start.X) > GetSystemMetrics(SM_CXDRAG) ||
             std::abs(position.Y - state->start.Y) > GetSystemMetrics(SM_CYDRAG)))
        {
            state->moved = true;
            if (!state->right && point.IsInContact()) drag::automatic(state->pressed.get(), point);
            if (state->holdTimer) state->holdTimer.Stop();
            if (std::exchange(state->holding, false)) handled = hold(state->pressed.get(), *state, input::HoldingState::Canceled);
        }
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
        if (action == PointerAction::Down) manipulation_pressed(*this, *state);
        auto captured = state->captured.get();
        if (action != PointerAction::Lost)
            handled |= send_pointer(captured ? captured : target, action, *state);
        if (root && !closing) handled |= manipulation_pointer(*this, action, *state);
        if (action == PointerAction::Up || action == PointerAction::Cancel || action == PointerAction::Lost)
        {
            state->dismissedFlyout = {};
            auto start = state->pressed.get();
            state->pressed = {};
            release_capture(state->captured.get(), state->pointer);
            if (state->holdTimer) state->holdTimer.Stop();
            bool tap = action == PointerAction::Up && target && root && start == target && target.XamlRoot() == root && !state->moved;
            auto held = std::exchange(state->holding, false);
            if (held && start)
                handled |= hold(start, *state, tap ? input::HoldingState::Completed : input::HoldingState::Canceled);
            auto device = point.PointerDeviceType();
            auto time = point.Timestamp();
            if (tap && (state->right || held))
            {
                lastTap = {};
                if (!state->holdHandled && target.IsRightTapEnabled())
                {
                    auto args = make_self<xaml::Input::implementation::RightTappedRoutedEventArgs>();
                    args->original.set(target);
                    args->point = position;
                    args->device = device;
                    auto value = args.as<xaml::Input::RightTappedRoutedEventArgs>();
                    bubble(target, [&](Node& node) { node.dispatch_RightTapped(value); });
                    handled |= value.Handled() || context(target, position);
                }
            }
            else if (tap && target.IsDoubleTapEnabled() && lastTap.get() == target && lastTapDevice == device &&
                time - lastTapTime <= 1000ull * GetDoubleClickTime() &&
                std::abs(lastTapPoint.X - position.X) <= GetSystemMetrics(SM_CXDOUBLECLK) &&
                std::abs(lastTapPoint.Y - position.Y) <= GetSystemMetrics(SM_CYDOUBLECLK))
            {
                lastTap = {};
                auto args = make_self<xaml::Input::implementation::DoubleTappedRoutedEventArgs>();
                args->original.set(target);
                args->point = position;
                args->device = device;
                auto value = args.as<xaml::Input::DoubleTappedRoutedEventArgs>();
                bubble(target, [&](Node& node) { node.dispatch_DoubleTapped(value); });
                handled |= value.Handled();
            }
            else if (tap)
            {
                lastTap = target;
                lastTapPoint = position;
                lastTapTime = time;
                lastTapDevice = device;
                if (target.IsTapEnabled())
                {
                    auto args = make_self<xaml::Input::implementation::TappedRoutedEventArgs>();
                    args->original.set(target);
                    args->point = position;
                    args->device = point.PointerDeviceType();
                    auto value = args.as<xaml::Input::TappedRoutedEventArgs>();
                    bubble(target, [&](Node& node) { node.dispatch_Tapped(value); });
                    handled |= value.Handled();
                }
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
        manipulation_leaving(value);
        if (!overlays.empty())
        {
            auto snapshot = overlays;
            for (auto const& layer : snapshot)
                if (layer.flyout.Target() == value)
                    get_self<xaml::Controls::Primitives::implementation::FlyoutBase>(layer.flyout)->close(true);
        }
        if (auto item = value.try_as<xaml::Controls::Control>(); item && item.IsFocusEngaged()) item.RemoveFocusEngagement();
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
