// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/ConnectedAnimation/ConnectedAnimation.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/ConnectedAnimationService/ConnectedAnimationService.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    using Manager = Xaml::Hosting::implementation::WindowsXamlManager;
    using Node = Xaml::implementation::UIElement;
    using Service = ConnectedAnimationService;
    using Effect = Animation::ConnectedAnimation;
    namespace composition = winrt::Microsoft::UI::Composition;

    Animation::ConnectedAnimationService Service::GetForCurrentView()
    {
        auto& owner = Manager::current();
        owner.verify();
        if (!owner.animations) owner.animations = make<ConnectedAnimationService>();
        return owner.animations;
    }

    Service::Easing Service::DefaultEasingFunction()
    {
        tracking.check_thread();
        if (!easing) easing = Manager::current().compositor.CreateCubicBezierEasingFunction({ .1f, .9f }, { .2f, 1 });
        return easing;
    }

    Effect Service::PrepareToAnimate(hstring const& key, Element const& source)
    {
        tracking.check_thread();
        if (!source || key.empty()) throw hresult_invalid_argument();
        auto next = make_self<ConnectedAnimation>(source);
        next->service = get_strong().as<Animation::ConnectedAnimationService>();
        auto& slot = pending.try_emplace(key, tracking).first->second;
        auto previous = slot.get();
        auto result = next.as<Effect>();
        slot.set(result);
        if (previous) previous.Cancel();
        return result;
    }

    Effect Service::GetAnimation(hstring const& key)
    {
        tracking.check_thread();
        auto it = pending.find(key);
        if (it == pending.end()) return nullptr;
        auto effect = it->second.get();
        pending.erase(it);
        auto data = get_self<ConnectedAnimation>(effect);
        if (data->closed || std::chrono::steady_clock::now() - data->prepared > std::chrono::seconds(3))
        {
            effect.Cancel();
            return nullptr;
        }
        return effect;
    }

    void Service::discard(Effect const& effect)
    {
        active.erase(get_abi(effect));
        std::erase_if(pending, [&](auto& pair) { return pair.second.get() == effect; });
    }

    void Service::close()
    {
        auto waiting = std::exchange(pending, {});
        auto playing = std::exchange(active, {});
        for (auto& [_, slot] : waiting) slot.get().Cancel();
        for (auto& [_, slot] : playing) slot.get().Cancel();
        easing = nullptr;
    }

    ConnectedAnimation::ConnectedAnimation(Element const& source)
    {
        auto bounds = get_self<Node>(source)->absolute();
        origin = { bounds.X, bounds.Y };
        size = { bounds.Width, bounds.Height, 1 };
        root = source.XamlRoot();
        config.set(Animation::GravityConnectedAnimationConfiguration());
    }

    void ConnectedAnimation::SetAnimationComponent(Component component, Custom const& custom)
    {
        tracking.check_thread();
        if (closed || batch) throw hresult_illegal_method_call();
        if (component < Component::OffsetX || component > Component::Scale) throw hresult_invalid_argument();
        if (custom) components[component] = custom;
        else components.erase(component);
    }

    void ConnectedAnimation::Cancel()
    {
        tracking.check_thread();
        finish(false);
    }

    void ConnectedAnimation::finish(bool notify)
    {
        if (std::exchange(closed, true)) return;
        auto self = get_strong().as<Effect>();
        if (auto scope = std::exchange(batch, nullptr))
            if (subscription) scope.Completed(std::exchange(subscription, event_token{}));
        if (auto owner = service.get()) get_self<Service>(owner)->discard(self);
        for (auto& [weak, name] : targets)
            if (auto visual = weak.get()) visual.StopAnimation(name);
        targets.clear();
        for (auto& [weak, group] : groups)
            if (auto visual = weak.get()) visual.StopAnimationGroup(group);
        groups.clear();
        if (notify) completed.notify(self, IInspectable{ nullptr });
    }

    bool ConnectedAnimation::TryStart(Element const& destination, List const& coordinated)
    {
        tracking.check_thread();
        if (!destination) throw hresult_invalid_argument();
        auto owner = service.get();
        if (!owner || closed || batch || size.x <= 0 || size.y <= 0) return false;
        auto scope = root.get();
        if (!scope || destination.XamlRoot() != scope) return false;
        auto node = get_self<Node>(destination);
        auto end = node->absolute();
        if (end.Width <= 0 || end.Height <= 0) return false;
        auto visual = node->GetVisualInternal();
        auto compositor = visual.Compositor();
        auto duration = owner.DefaultDuration();
        auto easing = owner.DefaultEasingFunction();
        auto configuration = Configuration();
        bool gravity = configuration.try_as<Animation::GravityConnectedAnimationConfiguration>() != nullptr;
        if (configuration.try_as<Animation::DirectConnectedAnimationConfiguration>())
            duration = std::min(duration, std::chrono::duration_cast<Service::Span>(std::chrono::milliseconds(167)));
        auto self = get_strong().as<Effect>();
        auto& running = get_self<Service>(owner)->active;
        running.try_emplace(get_abi(self), get_self<Service>(owner)->tracking).first->second.set(self);
        try
        {
            batch = compositor.CreateScopedBatch(composition::CompositionBatchTypes::Animation);
            subscription = batch.Completed([weak = get_weak()](auto const&, auto const&)
            {
                if (auto animation = weak.get()) animation->finish(true);
            });
            auto play = [&](Visual const& target, Component part, hstring const& name, composition::CompositionAnimation animation)
            {
                if (auto it = components.find(part); it != components.end())
                {
                    animation = it->second.try_as<composition::CompositionAnimation>();
                    if (!animation)
                    {
                        groups.emplace_back(make_weak(target), it->second);
                        target.StartAnimationGroup(it->second);
                        return;
                    }
                }
                targets.emplace_back(make_weak(target), name);
                target.StartAnimation(name, animation);
            };
            auto animate = [&](Visual const& target, bool primary)
            {
                auto offset = target.Offset();
                auto scalar = [&](Component part, hstring const& name, float from, float to)
                {
                    auto anim = compositor.CreateScalarKeyFrameAnimation();
                    anim.Duration(duration);
                    anim.InsertKeyFrame(0, from);
                    if (gravity && part == Component::OffsetY)
                        anim.InsertKeyFrame(.5f, (from + to) / 2 - std::min(80.f, std::abs(to - from) * .2f));
                    anim.InsertKeyFrame(1, to, easing);
                    play(target, part, name, anim);
                };
                scalar(Component::OffsetX, L"Offset.X", offset.x + origin.X - end.X, offset.x);
                scalar(Component::OffsetY, L"Offset.Y", offset.y + origin.Y - end.Y, offset.y);
                scalar(Component::CrossFade, L"Opacity", 0, target.Opacity());
                if (scale && primary)
                {
                    auto anim = compositor.CreateVector3KeyFrameAnimation();
                    auto final = target.Scale();
                    anim.Duration(duration);
                    anim.InsertKeyFrame(0, { final.x * size.x / end.Width, final.y * size.y / end.Height, final.z });
                    anim.InsertKeyFrame(1, final, easing);
                    play(target, Component::Scale, L"Scale", anim);
                }
            };
            animate(visual, true);
            if (coordinated)
                for (auto const& element : coordinated)
                    if (element && element != destination && element.XamlRoot() == scope)
                        animate(get_self<Node>(element)->GetVisualInternal(), false);
            batch.End();
            return true;
        }
        catch (...)
        {
            if (batch) { try { batch.End(); } catch (...) {} }
            Cancel();
            throw;
        }
    }
}
