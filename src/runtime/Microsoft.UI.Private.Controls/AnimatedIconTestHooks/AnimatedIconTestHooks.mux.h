// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.AnimatedIconTestHooks.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedIcon.mux.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct AnimatedIconTestHooks : AnimatedIconTestHooksT<AnimatedIconTestHooks>
    {
        using Icon = Xaml::Controls::AnimatedIcon;
        using Impl = Xaml::Controls::implementation::AnimatedIcon;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Icon, winrt::Windows::Foundation::IInspectable>;

        static void SetAnimationQueueBehavior(Icon const& icon, AnimatedIconAnimationQueueBehavior behavior)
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
        static void SetDurationMultiplier(Icon const& icon, float value)
        {
            if (icon) get_self<Impl>(icon)->durationMultiplier = value;
        }
        static void SetSpeedUpMultiplier(Icon const& icon, float value)
        {
            if (icon) get_self<Impl>(icon)->speedUpMultiplier = value;
        }
        static void SetQueueLength(Icon const& icon, int32_t length)
        {
            if (icon) get_self<Impl>(icon)->queueLength = static_cast<uint32_t>(std::max(0, length));
        }
        static hstring GetLastAnimationSegment(Icon const& icon) { return icon ? get_self<Impl>(icon)->lastSegment : hstring{}; }
        static hstring GetLastAnimationSegmentStart(Icon const& icon) { return icon ? get_self<Impl>(icon)->lastStart : hstring{}; }
        static hstring GetLastAnimationSegmentEnd(Icon const& icon) { return icon ? get_self<Impl>(icon)->lastEnd : hstring{}; }
        static event_token LastAnimationSegmentChanged(Handler const& handler) { return changed.add(handler); }
        static void LastAnimationSegmentChanged(event_token const& token) noexcept { changed.remove(token); }
        static void notify(Icon const& icon) { changed(icon, nullptr); }

    private:
        inline static event<Handler> changed;
    };
}
