// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Media/RevealHoverLight/RevealHoverLight.h"
#include "xaml/Microsoft.UI.Xaml.Media/RevealBrush/RevealBrush.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"

namespace winrt::Microsoft::UI::Private::Media::implementation
{
    using namespace std::chrono_literals;

    namespace
    {
        using Preview = UI::Xaml::Hosting::ElementCompositionPreview;
        using Node = UI::Xaml::implementation::UIElement;
        using Spot = UI::Composition::SpotLight;
        constexpr auto pointerPosition = L"pointer.Position + Vector3(0, 0, 256)";
        constexpr auto centeredPosition = L"Vector3((visual.Size.X / 2), (visual.Size.Y / 2), 256)";
        constexpr auto hoverAngle =
            L"ATan((Clamp(Max(visual.Size.X, visual.Size.Y) + 12, props.MinSize, props.MaxSize) * props.OuterAngleScale) / 256)";
        constexpr auto pressAngle = L"ATan(((47.25) * props.OuterAngleScale) / 256)";
        constexpr auto pressedEvent = L"Microsoft.UI.Xaml.UIElement.PointerPressed";
    }

    void RevealHoverLight::state_changed(Element const& element)
    {
        auto state = UI::Xaml::Media::implementation::RevealBrush::GetState(element);
        auto lights = element.Lights();
        bool hasPress{}, hasHover{};
        for (auto const& light : lights)
            if (auto hover = light.try_as<Media::RevealHoverLight>())
            {
                auto item = get_self<RevealHoverLight>(hover);
                (item->pressLight ? hasPress : hasHover) = true;
                item->go(state);
            }
        if (state == State::Normal) return;
        for (bool press : { false, true })
        {
            if (press ? hasPress : hasHover) continue;
            auto item = make_self<RevealHoverLight>();
            item->pressLight = press;
            item->go(state);
            lights.Append(item.as<UI::Xaml::Media::XamlLight>());
        }
    }

    void RevealHoverLight::OnConnected(Element const&)
    {
        materials.listen([weak = get_weak()] { if (auto self = weak.get()) self->refresh(); });
        refresh();
    }

    void RevealHoverLight::OnDisconnected(Element const& element)
    {
        release(element);
        materials.reset();
    }

    void RevealHoverLight::refresh()
    {
        auto element = owner.get();
        if (!element || !materials.resources) return;
        if (materials.resources->reveal_disabled())
        {
            release(element);
            return;
        }
        if (CompositionLight()) return;
        auto visual = Preview::GetElementVisual(element);
        auto compositor = visual.Compositor();
        auto light = compositor.CreateSpotLight();
        light.ConstantAttenuation(2);
        light.LinearAttenuation(.5f);
        light.InnerConeAngleInDegrees(0);
        light.OuterConeAngleInDegrees(0);
        light.InnerConeColor({ 255, 255, 255, 255 });
        light.OuterConeColor({ 255, 255, 255, 255 });
        auto props = compositor.CreatePropertySet();
        props.InsertScalar(L"MinSize", minSize);
        props.InsertScalar(L"MaxSize", maxSize);
        props.InsertScalar(L"OuterAngleScale", 1);
        properties.set(props);
        pointer.set(Preview::GetPointerPositionPropertySet(element));
        auto positionAnimation = compositor.CreateExpressionAnimation(centeredPosition);
        positionAnimation.SetReferenceParameter(L"pointer", pointer.get());
        positionAnimation.SetReferenceParameter(L"visual", visual);
        offset.set(positionAnimation);
        auto angleAnimation = compositor.CreateExpressionAnimation(pressLight ? pressAngle : hoverAngle);
        angleAnimation.SetReferenceParameter(L"props", props);
        angleAnimation.SetReferenceParameter(L"visual", visual);
        angle.set(angleAnimation);

        UI::Xaml::Input::PointerEventHandler handler = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto self = weak.get()) self->pointer_pressed();
        };
        pointerToken = Node::node(element).AddEvent(pressedEvent, handler, true);
        CompositionLight(light);
        transition(pressed ? Phase::Pressing : pointerOver ? Phase::Hover : Phase::Off);
    }

    void RevealHoverLight::release(Element const& element)
    {
        ++generation;
        completion.revoke();
        if (pointerToken.value) Node::node(element).RemoveEvent(pressedEvent, std::exchange(pointerToken, event_token{}));
        if (auto light = CompositionLight())
        {
            light.StopAnimation(L"Offset");
            light.StopAnimation(L"OuterConeAngle");
            CompositionLight(nullptr);
        }
        if (auto data = pointer.get()) data.Close();
        pointer.set(nullptr);
        properties.set(nullptr);
        angle.set(nullptr);
        offset.set(nullptr);
        on = false;
        phase = Phase::Off;
    }

    void RevealHoverLight::pointer_pressed()
    {
        centered = false;
        if (pressed && on) position(false);
    }

    void RevealHoverLight::position(bool center)
    {
        auto animation = offset.get();
        animation.Expression(center ? centeredPosition : pointerPosition);
        CompositionLight().StartAnimation(L"Offset", animation);
    }

    void RevealHoverLight::go(State state)
    {
        switch (state)
        {
        case State::Normal:
            centered = true;
            pressed = pointerOver = false;
            transition(Phase::Off);
            break;
        case State::PointerOver:
            centered = false;
            pressed = false;
            pointerOver = true;
            // A quick tap finishes its initial pulse before releasing.
            if (phase == Phase::SlowRelease) transition(Phase::FastRelease);
            else if (phase != Phase::Pressing && phase != Phase::FastRelease) transition(Phase::Hover);
            break;
        case State::Pressed:
            pressed = true;
            if (phase == Phase::Pressing || phase == Phase::FastRelease || phase == Phase::SlowRelease)
                transition(Phase::Hover);
            transition(Phase::Pressing);
            break;
        }
    }

    void RevealHoverLight::transition(Phase next)
    {
        auto light = CompositionLight().try_as<Spot>();
        if (!light) return;
        ++generation;
        completion.revoke();
        phase = next;
        on = next != Phase::Off;
        light.IsEnabled(on);
        auto props = properties.get();
        if (next == Phase::Off || next == Phase::Hover)
        {
            float intensity = on && !pressLight ? 1.f : 0.f;
            light.InnerConeIntensity(intensity);
            light.OuterConeIntensity(intensity);
            props.InsertScalar(L"OuterAngleScale", 1);
            if (!on)
            {
                light.StopAnimation(L"Offset");
                light.StopAnimation(L"OuterConeAngle");
                return;
            }
        }

        auto control = owner.get().try_as<UI::Xaml::Controls::Control>();
        bool keyboard = !control || control.FocusState() == UI::Xaml::FocusState::Keyboard;
        position(next == Phase::Pressing && centered && keyboard);
        light.StartAnimation(L"OuterConeAngle", angle.get());
        if (!pressLight || next == Phase::Hover) return;

        // A long press expands and fades over 1.5 seconds. Releasing early
        // switches to the shorter 266 ms continuation from its current value.
        auto compositor = light.Compositor();
        auto batch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
        auto linear = compositor.CreateLinearEasingFunction();
        auto press = compositor.CreateCubicBezierEasingFunction({ .5f, 0 }, { .6f, 1 });
        auto fade = compositor.CreateCubicBezierEasingFunction({ .33f, 0 }, { .67f, 1 });
        bool down = phase == Phase::Pressing;
        bool fast = phase == Phase::FastRelease;
        auto animate = [&](UI::Composition::CompositionObject const& target, hstring const& path,
            float value, winrt::Windows::Foundation::TimeSpan duration, UI::Composition::CompositionEasingFunction const& easing)
        {
            auto animation = compositor.CreateScalarKeyFrameAnimation();
            animation.Duration(materials.resources->animations_enabled() ? duration : 1ms);
            animation.InsertKeyFrame(1, value, easing);
            target.StartAnimation(path, animation);
        };
        UI::Composition::CompositionEasingFunction innerEasing = linear;
        UI::Composition::CompositionEasingFunction outerEasing = press;
        if (!down) innerEasing = outerEasing = fade;
        auto outerDuration = down ? 66ms : fast ? 266ms : 1500ms;
        animate(light, L"InnerConeIntensity", down ? 1.f : 0.f, down ? 66ms : fast ? 200ms : 1000ms, innerEasing);
        animate(light, L"OuterConeIntensity", down ? 1.f : 0.f, outerDuration, outerEasing);
        animate(props, L"OuterAngleScale", down ? 1.f : 4.44f, outerDuration, innerEasing);
        completion = batch.Completed(auto_revoke, [weak = get_weak(), id = generation](auto const&, auto const&)
        {
            auto self = weak.get();
            if (!self || self->generation != id) return;
            if (self->phase == Phase::Pressing) self->transition(self->pressed ? Phase::SlowRelease : Phase::FastRelease);
            else if (!self->pressed && self->pointerOver) self->transition(Phase::Hover);
        });
        batch.End();
    }

    hstring RevealHoverLight::GetId() { return id; }
}
