// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_CONNECTEDANIMATION_MEMBERS)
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
#else
#include "Media.Animation.ConnectedAnimationService.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    ConnectedAnimationService::Span ConnectedAnimationService::DefaultDuration() { tracking.check_thread(); return duration; }

    void ConnectedAnimationService::DefaultDuration(Span const& value)
    {
            tracking.check_thread();
            if (value.count() < 0) throw hresult_invalid_argument();
            duration = value;
        }

    void ConnectedAnimationService::DefaultEasingFunction(Easing const& value) { tracking.check_thread(); easing = value; }
}
#endif
