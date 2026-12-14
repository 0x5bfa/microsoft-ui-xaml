// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/ManipulationGesture.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/Bubbling.h"
#include "runtime/Microsoft.UI.Xaml.Input/ManipulationStartingRoutedEventArgs/ManipulationStartingRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/ManipulationStartedRoutedEventArgs/ManipulationStartedRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/ManipulationDeltaRoutedEventArgs/ManipulationDeltaRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/ManipulationInertiaStartingRoutedEventArgs/ManipulationInertiaStartingRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/ManipulationCompletedRoutedEventArgs/ManipulationCompletedRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/InertiaTranslationBehavior/InertiaTranslationBehavior.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/InertiaRotationBehavior/InertiaRotationBehavior.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/InertiaExpansionBehavior/InertiaExpansionBehavior.mux.h"

namespace mux::runtime
{
    using namespace winrt;
    namespace implargs = xaml::Input::implementation;
    using Node = xaml::implementation::UIElement;
    using Gesture = ManipulationGesture;

    namespace
    {
        template<class T>
        auto arguments(Gesture& gesture, Visual const& target)
        {
            auto args = make_self<T>();
            args->original.set(target);
            args->container.set(gesture.container.get());
            if constexpr (requires { args->sample; }) args->sample = gesture.sample;
            return args;
        }

        template<class T> void raise_motion(Visual const& target, T const& args)
        {
            bubble(target, [&](Node& node)
            {
                if constexpr (std::is_same_v<T, xaml::Input::ManipulationStartingRoutedEventArgs>)
                    node.dispatch_ManipulationStarting(args);
                else if constexpr (std::is_same_v<T, xaml::Input::ManipulationStartedRoutedEventArgs>)
                    node.dispatch_ManipulationStarted(args);
                else if constexpr (std::is_same_v<T, xaml::Input::ManipulationDeltaRoutedEventArgs>)
                    node.dispatch_ManipulationDelta(args);
                else if constexpr (std::is_same_v<T, xaml::Input::ManipulationInertiaStartingRoutedEventArgs>)
                    node.dispatch_ManipulationInertiaStarting(args);
                else node.dispatch_ManipulationCompleted(args);
            });
        }
    }

    Point Gesture::relative(Point point) const
    {
        if (auto element = container.get())
        {
            auto matrix = Node::node(element).world_transform();
            if (matrix.Invert())
            {
                auto result = matrix.TransformPoint({ point.X, point.Y });
                return { result.x, result.y };
            }
        }
        return point;
    }

    void Gesture::initialize(bool platform)
    {
        auto element = target.get();
        if (!element) { abandon(); return; }
        container = element;
        if (!system)
        {
            auto data = arguments<implargs::ManipulationStartingRoutedEventArgs>(*this, element);
            data->Mode(mode);
            raise_motion(element, data.as<xaml::Input::ManipulationStartingRoutedEventArgs>());
            handled |= data->Handled();
            if (finished) return;
            mode = data->Mode();
            auto space = data->Container();
            container = space;
            if (auto value = data->Pivot())
            {
                pivot = value.Center();
                radius = float(value.Radius());
                if (space)
                {
                    auto global = Node::node(space).world_transform().TransformPoint({ pivot.X, pivot.Y });
                    pivot = { global.x, global.y };
                }
            }
        }
        // All permits free translation in both directions. Rails are opt-in.
        if ((mode & Mode::All) == Mode::All)
            mode = mode & ~(Mode::TranslateRailsX | Mode::TranslateRailsY);
        if (!has(Mode::TranslateX | Mode::TranslateY | Mode::Rotate | Mode::Scale |
            Mode::TranslateRailsX | Mode::TranslateRailsY)) { abandon(); return; }
        if (platform) recognize();
    }

    void Gesture::start()
    {
        auto element = target.get();
        if (!element || finished || started) return;
        started = true;
        if (system) { DirectManipulation::begin(element); return; }
        auto args = arguments<implargs::ManipulationStartedRoutedEventArgs>(*this, element);
        raise_motion(element, args.as<xaml::Input::ManipulationStartedRoutedEventArgs>());
        handled |= args->Handled();
        complete |= args->complete;
    }

    void Gesture::update()
    {
        auto element = target.get();
        if (!element || finished || complete || !started) return;
        if (system) { DirectManipulation::update(element, sample, false); return; }
        auto args = arguments<implargs::ManipulationDeltaRoutedEventArgs>(*this, element);
        raise_motion(element, args.as<xaml::Input::ManipulationDeltaRoutedEventArgs>());
        handled |= args->Handled();
        complete |= args->complete;
        if (complete && !processing) finish();
    }

    Gesture::Inertia Gesture::inertia()
    {
        auto element = target.get();
        if (!element || finished || system) return nullptr;
        auto args = arguments<implargs::ManipulationInertiaStartingRoutedEventArgs>(*this, element);
        // Unspecified settings on this event are NaN. A newly activated,
        // standalone behavior retains its own zero-initialized properties.
        auto translation = make<implargs::InertiaTranslationBehavior>();
        translation.DesiredDeceleration(NAN);
        translation.DesiredDisplacement(NAN);
        args->TranslationBehavior(translation);
        auto rotation = make<implargs::InertiaRotationBehavior>();
        rotation.DesiredDeceleration(NAN);
        rotation.DesiredRotation(NAN);
        args->RotationBehavior(rotation);
        auto expansion = make<implargs::InertiaExpansionBehavior>();
        expansion.DesiredDeceleration(NAN);
        expansion.DesiredExpansion(NAN);
        args->ExpansionBehavior(expansion);
        auto value = args.as<Inertia>();
        raise_motion(element, value);
        handled |= args->Handled();
        return value;
    }

    void Gesture::abandon()
    {
        finished = true;
        if (timer) timer.Stop();
        timer = nullptr;
        points.clear();
        recognizer = nullptr;
    }

    void Gesture::finish()
    {
        if (finished) return;
        auto element = target.get();
        abandon();
        if (!element || !started) return;
        if (system) { DirectManipulation::update(element, sample, true); return; }
        auto args = arguments<implargs::ManipulationCompletedRoutedEventArgs>(*this, element);
        raise_motion(element, args.as<xaml::Input::ManipulationCompletedRoutedEventArgs>());
        handled |= args->Handled();
    }

    void Gesture::recognize()
    {
        using Flags = input::GestureSettings;
        auto flags = Flags::None;
        if (has(Mode::TranslateX)) flags |= Flags::ManipulationTranslateX;
        if (has(Mode::TranslateY)) flags |= Flags::ManipulationTranslateY;
        if (has(Mode::TranslateRailsX)) flags |= Flags::ManipulationTranslateRailsX;
        if (has(Mode::TranslateRailsY)) flags |= Flags::ManipulationTranslateRailsY;
        if (has(Mode::Rotate)) flags |= Flags::ManipulationRotate;
        if (has(Mode::Scale)) flags |= Flags::ManipulationScale;
        if (has(Mode::TranslateInertia)) flags |= Flags::ManipulationTranslateInertia;
        if (has(Mode::RotateInertia)) flags |= Flags::ManipulationRotateInertia;
        if (has(Mode::ScaleInertia)) flags |= Flags::ManipulationScaleInertia;
        Recognizer detector;
        detector.GestureSettings(flags);
        detector.AutoProcessInertia(true);
        detector.ShowGestureFeedback(false);
        if (radius > 0)
        {
            detector.PivotCenter(pivot);
            detector.PivotRadius(radius);
        }

        auto weak = weak_from_this();
        detector.ManipulationStarted([weak](auto&&, input::ManipulationStartedEventArgs const& args)
        {
            if (auto state = weak.lock(); state && !state->finished)
            {
                state->sample.position = state->relative(args.Position());
                state->sample.cumulative = args.Cumulative();
                state->start();
            }
        });
        detector.ManipulationUpdated([weak](auto&&, input::ManipulationUpdatedEventArgs const& args)
        {
            if (auto state = weak.lock(); state && !state->finished)
            {
                state->sample.position = state->relative(args.Position());
                state->sample.delta = args.Delta();
                state->sample.cumulative = args.Cumulative();
                state->sample.velocities = args.Velocities();
                state->update();
            }
        });
        detector.ManipulationInertiaStarting([weak](Recognizer const& sender, input::ManipulationInertiaStartingEventArgs const& args)
        {
            auto state = weak.lock();
            if (!state || state->finished || state->complete) return;
            state->sample.position = state->relative(args.Position());
            state->sample.delta = args.Delta();
            state->sample.cumulative = args.Cumulative();
            state->sample.velocities = args.Velocities();
            auto settings = state->inertia();
            if (state->finished) return;
            state->sample.inertial = true;
            if (!settings) return;
            if (auto item = settings.TranslationBehavior())
            {
                if (item.DesiredDeceleration() > 0) sender.InertiaTranslationDeceleration(float(item.DesiredDeceleration()));
                if (item.DesiredDisplacement() > 0) sender.InertiaTranslationDisplacement(float(item.DesiredDisplacement()));
            }
            if (auto item = settings.RotationBehavior())
            {
                if (item.DesiredDeceleration() > 0) sender.InertiaRotationDeceleration(float(item.DesiredDeceleration()));
                if (item.DesiredRotation() > 0) sender.InertiaRotationAngle(float(item.DesiredRotation()));
            }
            if (auto item = settings.ExpansionBehavior())
            {
                if (item.DesiredDeceleration() > 0) sender.InertiaExpansionDeceleration(float(item.DesiredDeceleration()));
                if (item.DesiredExpansion() > 0) sender.InertiaExpansion(float(item.DesiredExpansion()));
            }
        });
        detector.ManipulationCompleted([weak](auto&&, input::ManipulationCompletedEventArgs const& args)
        {
            if (auto state = weak.lock(); state && !state->finished)
            {
                state->sample.position = state->relative(args.Position());
                state->sample.cumulative = args.Cumulative();
                state->sample.velocities = args.Velocities();
                state->finish();
            }
        });
        recognizer = detector;
    }

    // HWND hosts and injected contacts have no island PointerPoint for the
    // platform recognizer. Compute the similarity transform of the contacts.
    void Gesture::move(input::PointerPoint const& point)
    {
        auto found = points.find(point.PointerId());
        if (found == points.end()) return;
        auto next = point.Position();
        auto previous = found->second;
        if (previous == next) return;
        auto count = float(points.size());
        Point oldCenter{};
        for (auto const& [id, p] : points)
        {
            oldCenter.X += p.X / count;
            oldCenter.Y += p.Y / count;
        }
        Point center{ oldCenter.X + (next.X - previous.X) / count, oldCenter.Y + (next.Y - previous.Y) / count };
        auto origin = count == 1 && !started ? initial : oldCenter;
        auto x = center.X - origin.X, y = center.Y - origin.Y;
        if (!started && count == 1 && std::abs(x) < GetSystemMetrics(SM_CXDRAG) &&
            std::abs(y) < GetSystemMetrics(SM_CYDRAG)) return;
        if (!started && count == 1)
        {
            if (has(Mode::TranslateRailsX) && std::abs(x) > 2 * std::abs(y)) rail = 1;
            if (has(Mode::TranslateRailsY) && std::abs(y) > 2 * std::abs(x)) rail = 2;
        }
        Delta delta{ {}, 1 };
        if (has(Mode::TranslateX | Mode::TranslateRailsX) && rail != 2) delta.Translation.X = x;
        if (has(Mode::TranslateY | Mode::TranslateRailsY) && rail != 1) delta.Translation.Y = y;
        if (count > 1 || (radius > 0 && has(Mode::Rotate)))
        {
            auto a = count == 1 ? pivot : oldCenter;
            auto b = count == 1 ? pivot : center;
            double dot{}, cross{}, before{}, after{};
            for (auto const& [id, p] : points)
            {
                auto q = id == point.PointerId() ? next : p;
                auto u = p.X - a.X, v = p.Y - a.Y;
                auto r = q.X - b.X, s = q.Y - b.Y;
                dot += u * r + v * s;
                cross += u * s - v * r;
                before += u * u + v * v;
                after += r * r + s * s;
            }
            if (before > 0 && after > 0)
            {
                if (has(Mode::Rotate))
                {
                    auto weight = count == 1 ? std::min(1., std::sqrt(before) / radius) : 1.;
                    delta.Rotation = float(std::atan2(cross, dot) * (180. / 3.141592653589793) * weight);
                }
                if (count > 1 && has(Mode::Scale))
                {
                    diameter = float(2 * std::sqrt(after / count));
                    delta.Expansion = diameter - float(2 * std::sqrt(before / count));
                    delta.Scale = float(std::sqrt(after / before));
                }
            }
        }
        found->second = next;
        if (delta == Delta{ {}, 1 }) return;
        auto time = point.Timestamp();
        float ms = time > timestamp ? std::max(1.f, float(time - timestamp) / 1000.f) : 16.f;
        timestamp = time;
        if (!started)
        {
            sample.position = relative(origin);
            start();
            if (finished || complete) return;
        }
        sample.position = relative(center);
        sample.velocities = { { delta.Translation.X / ms, delta.Translation.Y / ms }, delta.Rotation / ms, delta.Expansion / ms };
        sample.delta = delta;
        accumulate();
        update();
    }

    void Gesture::accumulate()
    {
        auto& value = sample.cumulative;
        value.Translation.X += sample.delta.Translation.X;
        value.Translation.Y += sample.delta.Translation.Y;
        value.Scale *= sample.delta.Scale;
        value.Rotation += sample.delta.Rotation;
        value.Expansion += sample.delta.Expansion;
    }

    void Gesture::coast()
    {
        auto speed = sample.velocities;
        if (!has(Mode::TranslateInertia)) speed.Linear = {};
        if (!has(Mode::RotateInertia)) speed.Angular = 0;
        if (!has(Mode::ScaleInertia)) speed.Expansion = 0;
        auto linear = std::hypot(speed.Linear.X, speed.Linear.Y);
        auto element = target.get();
        if (!started || !element || !element.DispatcherQueue() ||
            (linear < .01f && std::abs(speed.Angular) < .01f && std::abs(speed.Expansion) < .01f))
        {
            finish();
            return;
        }
        auto settings = inertia();
        if (finished) return;
        sample.velocities = speed;
        auto deceleration = [](float speed, double desired, double distance)
        {
            if (distance > 0) return float(speed * speed / (2 * distance));
            return desired > 0 ? float(desired) : .002f;
        };
        auto travel = settings ? settings.TranslationBehavior() : nullptr;
        auto turn = settings ? settings.RotationBehavior() : nullptr;
        auto stretch = settings ? settings.ExpansionBehavior() : nullptr;
        auto a = deceleration(linear, travel ? travel.DesiredDeceleration() : 0, travel ? travel.DesiredDisplacement() : 0);
        if (linear > 0) slowdown.Linear = { a * std::abs(speed.Linear.X) / linear, a * std::abs(speed.Linear.Y) / linear };
        slowdown.Angular = deceleration(speed.Angular, turn ? turn.DesiredDeceleration() : 0, turn ? turn.DesiredRotation() : 0);
        slowdown.Expansion = deceleration(speed.Expansion, stretch ? stretch.DesiredDeceleration() : 0, stretch ? stretch.DesiredExpansion() : 0);
        sample.inertial = true;
        timer = element.DispatcherQueue().CreateTimer();
        timer.Interval(std::chrono::milliseconds(16));
        timer.IsRepeating(true);
        timer.Tick([weak = weak_from_this(), last = std::chrono::steady_clock::now()](Timer const& sender, auto&&) mutable
        {
            auto gesture = weak.lock();
            if (!gesture || gesture->finished || !gesture->target.get()) { sender.Stop(); return; }
            auto now = std::chrono::steady_clock::now();
            gesture->tick(std::chrono::duration<double, std::milli>(now - last).count());
            last = now;
        });
        timer.Start();
    }

    void Gesture::tick(double ms)
    {
        auto step = [ms](float& speed, float rate)
        {
            if (!speed || !(rate > 0)) { speed = 0; return 0.f; }
            auto t = std::min(ms, std::abs(double(speed)) / rate);
            auto old = speed;
            speed = std::copysign(float(std::max(0., std::abs(double(speed)) - rate * ms)), old);
            return float((old + speed) * .5 * t);
        };
        auto& speed = sample.velocities;
        auto& delta = sample.delta;
        delta.Translation = { step(speed.Linear.X, slowdown.Linear.X), step(speed.Linear.Y, slowdown.Linear.Y) };
        delta.Rotation = step(speed.Angular, slowdown.Angular);
        delta.Expansion = std::max(1.f - diameter, step(speed.Expansion, slowdown.Expansion));
        if (!diameter) delta.Expansion = 0;
        delta.Scale = diameter > 0 ? (diameter + delta.Expansion) / diameter : 1;
        diameter += delta.Expansion;
        sample.position.X += delta.Translation.X;
        sample.position.Y += delta.Translation.Y;
        accumulate();
        update();
        if (speed == input::ManipulationVelocities{}) finish();
    }

    bool Gesture::feed(PointerAction action, PointerState& state, bool platform)
    {
        if (finished || processing || state.samples.empty()) return false;
        handled = false;
        struct Processing
        {
            bool& active;
            ~Processing() { active = false; }
        } guard{ processing };
        processing = true;
        auto point = state.samples.front();
        auto id = point.PointerId();
        if (action == PointerAction::Down && points.empty())
        {
            sample.device = point.PointerDeviceType();
            timestamp = point.Timestamp();
            initialize(platform);
        }
        if (!finished && action == PointerAction::Down)
        {
            initial = points[id] = point.Position();
            if (points.size() > 1) rail = 0;
            if (auto detector = recognizer) detector.ProcessDownEvent(point);
        }
        else if (!finished && points.contains(id))
        {
            if (action == PointerAction::Move)
            {
                // The recognizer consumes GetIntermediatePoints in its original
                // order. Only the per-sample fallback below walks oldest first.
                if (auto detector = recognizer)
                {
                    auto history = single_threaded_vector<input::PointerPoint>(Points(state.samples));
                    try { detector.ProcessMoveEvents(history); }
                    catch (hresult_error const& error)
                    {
                        if (error.code() != INPUT_E_OUT_OF_ORDER) throw;
                    }
                }
                else
                {
                    // Handlers can pump pointer input and replace the host's samples.
                    auto samples = state.samples;
                    for (auto it = samples.rbegin(); it != samples.rend() && !finished && !complete; ++it) move(*it);
                }
            }
            else if (action == PointerAction::Up)
            {
                if (auto detector = recognizer)
                {
                    points.erase(id);
                    detector.ProcessUpEvent(point);
                    if (points.empty() && !started) abandon();
                }
                else
                {
                    move(point);
                    points.erase(id);
                    if (!finished && !complete && points.empty())
                    {
                        if (point.Timestamp() > timestamp + 100000) sample.velocities = {};
                        coast();
                    }
                    else if (points.size() == 1) initial = points.begin()->second;
                }
            }
            else if (action == PointerAction::Cancel || action == PointerAction::Lost) finish();
        }
        if (complete) finish();
        if (started)
        {
            state.moved = true;
            if (state.holdTimer) state.holdTimer.Stop();
        }
        return handled || (system && started);
    }
}
