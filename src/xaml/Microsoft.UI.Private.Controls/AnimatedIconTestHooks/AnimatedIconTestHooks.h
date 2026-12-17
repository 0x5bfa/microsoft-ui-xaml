// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.AnimatedIconTestHooks.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/AnimatedIcon/AnimatedIcon.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct AnimatedIconTestHooks : AnimatedIconTestHooksT<AnimatedIconTestHooks>
    {
        using Icon = Xaml::Controls::AnimatedIcon;
        using Impl = Xaml::Controls::implementation::AnimatedIcon;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Icon, winrt::Windows::Foundation::IInspectable>;

        static void SetAnimationQueueBehavior(Icon const& icon, AnimatedIconAnimationQueueBehavior behavior);
        static void SetDurationMultiplier(Icon const& icon, float value);
        static void SetSpeedUpMultiplier(Icon const& icon, float value);
        static void SetQueueLength(Icon const& icon, int32_t length);
        static hstring GetLastAnimationSegment(Icon const& icon);
        static hstring GetLastAnimationSegmentStart(Icon const& icon);
        static hstring GetLastAnimationSegmentEnd(Icon const& icon);
        static event_token LastAnimationSegmentChanged(Handler const& handler);
        static void LastAnimationSegmentChanged(event_token const& token) noexcept;
        static void notify(Icon const& icon);

    private:
        inline static event<Handler> changed;
    };
}
