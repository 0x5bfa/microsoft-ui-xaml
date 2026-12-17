// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.AnimatedIconTestHooks.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    void AnimatedIconTestHooks::SetAnimationQueueBehavior(Icon const& icon, AnimatedIconAnimationQueueBehavior behavior)
    {
            if (!icon) return;
            auto impl = get_self<Impl>(icon);
            impl->behavior = behavior;
            if (behavior == AnimatedIconAnimationQueueBehavior::Cut)
            {
                impl->pending.clear();
                impl->requested = impl->current;
            }
        }

    void AnimatedIconTestHooks::SetDurationMultiplier(Icon const& icon, float value)
    {
            if (icon) get_self<Impl>(icon)->durationMultiplier = value;
        }

    void AnimatedIconTestHooks::SetSpeedUpMultiplier(Icon const& icon, float value)
    {
            if (icon) get_self<Impl>(icon)->speedUpMultiplier = value;
        }

    void AnimatedIconTestHooks::SetQueueLength(Icon const& icon, int32_t length)
    {
            if (icon) get_self<Impl>(icon)->queueLength = static_cast<uint32_t>(std::max(0, length));
        }

    hstring AnimatedIconTestHooks::GetLastAnimationSegment(Icon const& icon) { return icon ? get_self<Impl>(icon)->lastSegment : hstring{}; }

    hstring AnimatedIconTestHooks::GetLastAnimationSegmentStart(Icon const& icon) { return icon ? get_self<Impl>(icon)->lastStart : hstring{}; }

    hstring AnimatedIconTestHooks::GetLastAnimationSegmentEnd(Icon const& icon) { return icon ? get_self<Impl>(icon)->lastEnd : hstring{}; }

    event_token AnimatedIconTestHooks::LastAnimationSegmentChanged(Handler const& handler) { return changed.add(handler); }

    void AnimatedIconTestHooks::LastAnimationSegmentChanged(event_token const& token) noexcept { changed.remove(token); }

    void AnimatedIconTestHooks::notify(Icon const& icon) { changed(icon, nullptr); }
}
