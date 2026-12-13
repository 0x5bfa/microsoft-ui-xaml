// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ScrollPresenterTestHooks/ScrollPresenterTestHooks.mux.h"
#include "controls/ScrollPresenter/ScrollPresenter.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using Hooks = UI::Private::Controls::implementation::ScrollPresenterTestHooks;
    void ScrollPresenter::attach(Axis& axis, Controller const& controller, bool across)
    {
        auto old = axis.controller.get();
        if (old == controller) return;
        axis.to.revoke();
        axis.by.revoke();
        axis.velocity.revoke();
        axis.changed.revoke();
        axis.pan.revoke();
        if (old)
            if (auto info = old.PanningInfo())
                info.SetPanningElementExpressionAnimationSources(nullptr, L"", L"", L"", L"");
        axis.controller.set(controller);
        if (controller)
        {
            auto weak = get_weak();
            axis.to = controller.ScrollToRequested(auto_revoke,
                [weak, across](Controller const& sender, Primitives::ScrollControllerScrollToRequestedEventArgs const& args)
            {
                if (auto view = weak.get())
                    args.CorrelationId(view->scroll(across ? args.Offset() : view->x, across ? view->y : args.Offset(),
                        args.Options(), sender, view->next_id()));
            });
            axis.by = controller.ScrollByRequested(auto_revoke,
                [weak, across](Controller const& sender, Primitives::ScrollControllerScrollByRequestedEventArgs const& args)
            {
                if (auto view = weak.get())
                    args.CorrelationId(view->scroll(view->x + (across ? args.OffsetDelta() : 0),
                        view->y + (across ? 0 : args.OffsetDelta()), args.Options(), sender, view->next_id()));
            });
            axis.velocity = controller.AddScrollVelocityRequested(auto_revoke,
                [weak, across](Controller const& sender, Primitives::ScrollControllerAddScrollVelocityRequestedEventArgs const& args)
            {
                if (auto view = weak.get())
                {
                    auto speed = args.OffsetVelocity();
                    Center rate{ nullptr };
                    if (auto decay = args.InertiaDecayRate())
                        rate = Point{ across ? decay.Value() : .95f, across ? .95f : decay.Value() };
                    args.CorrelationId(view->velocity({ across ? speed : 0.f, across ? 0.f : speed }, rate, sender));
                }
            });
            if (auto info = controller.PanningInfo())
            {
                axis.changed = info.Changed(auto_revoke, [weak, across](auto&&, auto&&)
                {
                    if (auto view = weak.get()) view->panning(across ? view->horizontal : view->vertical, across);
                });
                axis.pan = info.PanRequested(auto_revoke,
                    [weak, across](auto&&, Primitives::ScrollControllerPanRequestedEventArgs const& args)
                {
                    if (auto view = weak.get())
                    {
                        auto source = across ? view->horizontal.input : view->vertical.input;
                        if (!source) return;
                        try
                        {
                            source.TryRedirectForManipulation(args.PointerPoint());
                            args.Handled(true);
                        }
                        catch (hresult_access_denied const&) {}
                    }
                });
            }
        }
        panning(axis, across);
        sync_controls();
    }

    void ScrollPresenter::panning(Axis& axis, bool across)
    {
        using namespace UI::Composition::Interactions;
        auto& other = across ? vertical : horizontal;
        if (axis.input && axis.input != other.input)
        {
            tracker.InteractionSources().Remove(axis.input);
            Hooks::sources(presenter());
        }
        axis.input = nullptr;
        axis.sources = nullptr;
        auto controller = axis.controller.get();
        auto info = controller ? controller.PanningInfo() : nullptr;
        if (!info || !info.PanningElementAncestor()) return;
        ensure_tracker();
        auto visual = node(info.PanningElementAncestor()).GetVisualInternal();
        auto compositor = visual.Compositor();
        if (other.input && other.input.Source() == visual) axis.input = other.input;
        else
        {
            axis.input = InputSource::Create(visual);
            tracker.InteractionSources().Add(axis.input);
            Hooks::sources(presenter());
        }
        auto panX = info.PanOrientation() == Controls::Orientation::Horizontal;
        if (panX)
        {
            axis.input.IsPositionXRailsEnabled(info.IsRailEnabled());
            axis.input.PositionXSourceMode(InteractionSourceMode::EnabledWithoutInertia);
        }
        else
        {
            axis.input.IsPositionYRailsEnabled(info.IsRailEnabled());
            axis.input.PositionYSourceMode(InteractionSourceMode::EnabledWithoutInertia);
        }
        axis.sources = compositor.CreatePropertySet();
        axis.sources.InsertScalar(L"MinOffset", 0);
        axis.sources.InsertScalar(L"Multiplier", 1);
        sync_controls();
        info.SetPanningElementExpressionAnimationSources(axis.sources, L"MinOffset", L"MaxOffset", L"Offset", L"Multiplier");

        // A controller's pan orientation is independent of the dimension it drives.
        auto rule = CompositionConditionalValue::Create(compositor);
        rule.Condition(compositor.CreateExpressionAnimation(L"true"));
        hstring component = across ? L".X" : L".Y";
        auto movement = compositor.CreateExpressionAnimation(
            hstring(L"Clamp(data.Multiplier * source.DeltaPosition") + (panX ? L".X" : L".Y") +
            L", it.Position" + component + L" - it.MaxPosition" + component +
            L", it.Position" + component + L" - it.MinPosition" + component + L")");
        movement.SetReferenceParameter(L"data", axis.sources);
        movement.SetReferenceParameter(L"source", axis.input);
        movement.SetReferenceParameter(L"it", tracker);
        rule.Value(movement);
        auto rules = single_threaded_vector<CompositionConditionalValue>();
        rules.Append(rule);
        if (across) axis.input.ConfigureDeltaPositionXModifiers(rules);
        else axis.input.ConfigureDeltaPositionYModifiers(rules);
    }

    void ScrollPresenter::sync_controls()
    {
        auto sync = [](Axis& axis, ScrollingScrollMode mode, double range, double position, double page)
        {
            if (range < .0001) range = 0;
            if (axis.sources)
            {
                axis.sources.InsertScalar(L"MaxOffset", float(range));
                axis.sources.InsertScalar(L"Offset", float(std::min(range, position)));
            }
            if (auto controller = axis.controller.get())
            {
                controller.SetIsScrollable(mode == ScrollingScrollMode::Enabled);
                controller.SetValues(0, range, std::min(range, position), page);
            }
        };
        sync(horizontal, ComputedHorizontalScrollMode(), ScrollableWidth(), x, ViewportWidth());
        sync(vertical, ComputedVerticalScrollMode(), ScrollableHeight(), y, ViewportHeight());
    }

    void ScrollPresenter::class_PointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        if (!Content()) return;
        using Device = UI::Input::PointerDeviceType;
        auto type = args.Pointer().PointerDeviceType();
        if (type == Device::Mouse) return;
        auto kind = type == Device::Touch ? ScrollingInputKinds::Touch : ScrollingInputKinds::Pen;
        if ((IgnoredInputKinds() & kind) != ScrollingInputKinds::None) return;
        ensure_tracker();
        try { input.TryRedirectForManipulation(args.GetCurrentPoint(nullptr)); }
        catch (hresult_access_denied const&) {}
    }

    void ScrollPresenter::class_PointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        if ((IgnoredInputKinds() & ScrollingInputKinds::MouseWheel) != ScrollingInputKinds::None || !Content()) return;
        using Keys = mux::runtime::Modifiers;
        auto point = args.GetCurrentPoint(self());
        auto delta = point.Properties().MouseWheelDelta() / 120.;
        if ((args.KeyModifiers() & Keys::Control) != Keys::None && ZoomMode() == ScrollingZoomMode::Enabled)
        {
            auto p = point.Position();
            auto factor = float(zoom * std::pow(1.1, delta));
            if ((factor > zoom && zoom < MaxZoomFactor()) || (factor < zoom && zoom > MinZoomFactor()))
            {
                ZoomTo(factor, Point{ p.X, p.Y }, ScrollingZoomOptions(ScrollingAnimationMode::Disabled));
                args.Handled(ZoomChainMode() != ScrollingChainMode::Always);
            }
            else args.Handled(ZoomChainMode() == ScrollingChainMode::Never);
            return;
        }
        bool across = point.Properties().IsHorizontalMouseWheel();
        double distance = 48 * (across ? delta : -delta);
        across |= (args.KeyModifiers() & Keys::Shift) != Keys::None || !ScrollableHeight();
        auto mode = across ? ComputedHorizontalScrollMode() : ComputedVerticalScrollMode();
        auto chain = across ? HorizontalScrollChainMode() : VerticalScrollChainMode();
        auto position = across ? x : y;
        auto limit = across ? ScrollableWidth() : ScrollableHeight();
        if (mode == ScrollingScrollMode::Enabled && std::clamp(position + distance, 0., limit) != position)
        {
            ScrollBy(across ? distance : 0, across ? 0 : distance, ScrollingScrollOptions(ScrollingAnimationMode::Disabled));
            args.Handled(chain != ScrollingChainMode::Always);
        }
        else args.Handled(chain == ScrollingChainMode::Never);
    }

    void ScrollPresenter::class_KeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = mux::runtime::Key;
        auto key = args.Key();
        auto kind = key >= Key::GamepadA && key <= Key::GamepadRightThumbstickLeft ?
            ScrollingInputKinds::Gamepad : ScrollingInputKinds::Keyboard;
        if ((IgnoredInputKinds() & kind) != ScrollingInputKinds::None) return;
        auto left = x, top = y;
        switch (key)
        {
        case Key::Up: case Key::GamepadDPadUp: top -= ViewportHeight() * .15; break;
        case Key::Down: case Key::GamepadDPadDown: top += ViewportHeight() * .15; break;
        case Key::Left: case Key::GamepadDPadLeft: left -= ViewportWidth() * .15; break;
        case Key::Right: case Key::GamepadDPadRight: left += ViewportWidth() * .15; break;
        case Key::PageUp: case Key::GamepadLeftTrigger: top -= ViewportHeight(); break;
        case Key::PageDown: case Key::GamepadRightTrigger: top += ViewportHeight(); break;
        case Key::Home: if (ScrollableHeight()) top = 0; else left = 0; break;
        case Key::End: if (ScrollableHeight()) top = ScrollableHeight(); else left = ScrollableWidth(); break;
        default: return;
        }
        left = ComputedHorizontalScrollMode() == ScrollingScrollMode::Enabled ? std::clamp(left, 0., ScrollableWidth()) : x;
        top = ComputedVerticalScrollMode() == ScrollingScrollMode::Enabled ? std::clamp(top, 0., ScrollableHeight()) : y;
        if (left != x || top != y) args.Handled(ScrollTo(left, top) != -1);
    }
}
