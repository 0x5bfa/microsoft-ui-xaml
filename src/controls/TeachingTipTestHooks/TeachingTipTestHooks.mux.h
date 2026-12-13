// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.TeachingTipTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct TeachingTipTestHooks : TeachingTipTestHooksT<TeachingTipTestHooks>
    {
        using Tip = Xaml::Controls::TeachingTip;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Tip, winrt::Windows::Foundation::IInspectable>;
        using Easing = UI::Composition::CompositionEasingFunction;
        using Duration = winrt::Windows::Foundation::TimeSpan;
        using Rect = winrt::Windows::Foundation::Rect;

        static void SetExpandEasingFunction(Tip const&, Easing const&);
        static void SetContractEasingFunction(Tip const&, Easing const&);
        static void SetTipShouldHaveShadow(Tip const&, bool);
        static void SetContentElevation(Tip const&, float);
        static void SetTailElevation(Tip const&, float);
        static void SetUseTestScreenBounds(Tip const&, bool);
        static void SetTestScreenBounds(Tip const&, Rect const&);
        static void SetUseTestWindowBounds(Tip const&, bool);
        static void SetTestWindowBounds(Tip const&, Rect const&);
        static void SetTipFollowsTarget(Tip const&, bool);
        static void SetReturnTopForOutOfWindowPlacement(Tip const&, bool);
        static void SetExpandAnimationDuration(Tip const&, Duration const&);
        static void SetContractAnimationDuration(Tip const&, Duration const&);

        static bool GetIsIdle(Tip const&);
        static Xaml::Controls::TeachingTipPlacementMode GetEffectivePlacement(Tip const&);
        static Xaml::Controls::TeachingTipHeroContentPlacementMode GetEffectiveHeroContentPlacement(Tip const&);
        static double GetVerticalOffset(Tip const&);
        static double GetHorizontalOffset(Tip const&);
        static Xaml::Visibility GetTitleVisibility(Tip const&);
        static Xaml::Visibility GetSubtitleVisibility(Tip const&);
        static Xaml::Controls::Primitives::Popup GetPopup(Tip const&);

        inline static event<Handler> onOpenedStatus;
        static event_token OpenedStatusChanged(Handler const& value) { return onOpenedStatus.add(value); }
        static void OpenedStatusChanged(event_token const& token) noexcept { onOpenedStatus.remove(token); }
        inline static event<Handler> onIdleStatus;
        static event_token IdleStatusChanged(Handler const& value) { return onIdleStatus.add(value); }
        static void IdleStatusChanged(event_token const& token) noexcept { onIdleStatus.remove(token); }
        inline static event<Handler> onOffset;
        static event_token OffsetChanged(Handler const& value) { return onOffset.add(value); }
        static void OffsetChanged(event_token const& token) noexcept { onOffset.remove(token); }
        inline static event<Handler> onEffectivePlacement;
        static event_token EffectivePlacementChanged(Handler const& value) { return onEffectivePlacement.add(value); }
        static void EffectivePlacementChanged(event_token const& token) noexcept { onEffectivePlacement.remove(token); }
        inline static event<Handler> onEffectiveHeroContentPlacement;
        static event_token EffectiveHeroContentPlacementChanged(Handler const& value) { return onEffectiveHeroContentPlacement.add(value); }
        static void EffectiveHeroContentPlacementChanged(event_token const& token) noexcept { onEffectiveHeroContentPlacement.remove(token); }
        inline static event<Handler> onTitleVisibility;
        static event_token TitleVisibilityChanged(Handler const& value) { return onTitleVisibility.add(value); }
        static void TitleVisibilityChanged(event_token const& token) noexcept { onTitleVisibility.remove(token); }
        inline static event<Handler> onSubtitleVisibility;
        static event_token SubtitleVisibilityChanged(Handler const& value) { return onSubtitleVisibility.add(value); }
        static void SubtitleVisibilityChanged(event_token const& token) noexcept { onSubtitleVisibility.remove(token); }
    };
}
