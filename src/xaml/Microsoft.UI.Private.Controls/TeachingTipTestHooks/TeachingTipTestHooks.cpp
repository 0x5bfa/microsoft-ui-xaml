// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/TeachingTipTestHooks/TeachingTipTestHooks.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    using TipImpl = Xaml::Controls::implementation::TeachingTip;

    void TeachingTipTestHooks::SetExpandEasingFunction(Tip const& control, Easing const& value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_expandEasing.set(value);
    }

    void TeachingTipTestHooks::SetContractEasingFunction(Tip const& control, Easing const& value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_contractEasing.set(value);
    }

    void TeachingTipTestHooks::SetTipShouldHaveShadow(Tip const& control, bool value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_shadow = value;
        tip->UpdateShadow();
    }

    void TeachingTipTestHooks::SetContentElevation(Tip const& control, float value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_contentElevation = value;
        tip->UpdateElevation(tip->m_contentRootGrid.get(), value);
    }

    void TeachingTipTestHooks::SetTailElevation(Tip const& control, float value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_tailElevation = value;
        tip->UpdateElevation(tip->m_tailPolygon.get(), value);
    }

    void TeachingTipTestHooks::SetUseTestScreenBounds(Tip const& control, bool value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_useTestScreen = value;
    }

    void TeachingTipTestHooks::SetTestScreenBounds(Tip const& control, Rect const& value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_testScreen = value;
    }

    void TeachingTipTestHooks::SetUseTestWindowBounds(Tip const& control, bool value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_useTestWindow = value;
    }

    void TeachingTipTestHooks::SetTestWindowBounds(Tip const& control, Rect const& value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_testWindow = value;
    }

    void TeachingTipTestHooks::SetTipFollowsTarget(Tip const& control, bool value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_follow = value;
        tip->AttachTarget();
    }

    void TeachingTipTestHooks::SetReturnTopForOutOfWindowPlacement(Tip const& control, bool value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_returnTop = value;
    }

    void TeachingTipTestHooks::SetExpandAnimationDuration(Tip const& control, Duration const& value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_expandDuration = value;
    }

    void TeachingTipTestHooks::SetContractAnimationDuration(Tip const& control, Duration const& value)
    {
        if (!control) return;
        auto tip = get_self<TipImpl>(control);
        tip->m_contractDuration = value;
    }

    bool TeachingTipTestHooks::GetIsIdle(Tip const& control)
    {
        return !control || get_self<TipImpl>(control)->IsIdle();
    }

    Xaml::Controls::TeachingTipPlacementMode TeachingTipTestHooks::GetEffectivePlacement(Tip const& control)
    {
        return control ? get_self<TipImpl>(control)->m_placement : Xaml::Controls::TeachingTipPlacementMode::Auto;
    }

    Xaml::Controls::TeachingTipHeroContentPlacementMode TeachingTipTestHooks::GetEffectiveHeroContentPlacement(Tip const& control)
    {
        return control ? get_self<TipImpl>(control)->m_heroPlacement : Xaml::Controls::TeachingTipHeroContentPlacementMode::Auto;
    }

    double TeachingTipTestHooks::GetVerticalOffset(Tip const& control)
    {
        auto popup = GetPopup(control);
        return popup ? popup.VerticalOffset() : 0.;
    }

    double TeachingTipTestHooks::GetHorizontalOffset(Tip const& control)
    {
        auto popup = GetPopup(control);
        return popup ? popup.HorizontalOffset() : 0.;
    }

    Xaml::Visibility TeachingTipTestHooks::GetTitleVisibility(Tip const& control)
    {
        if (control)
            if (auto part = get_self<TipImpl>(control)->GetTemplateChild(L"TitleTextBlock").try_as<Xaml::UIElement>())
                return part.Visibility();
        return Xaml::Visibility::Collapsed;
    }

    Xaml::Visibility TeachingTipTestHooks::GetSubtitleVisibility(Tip const& control)
    {
        if (control)
            if (auto part = get_self<TipImpl>(control)->GetTemplateChild(L"SubtitleTextBlock").try_as<Xaml::UIElement>())
                return part.Visibility();
        return Xaml::Visibility::Collapsed;
    }

    Xaml::Controls::Primitives::Popup TeachingTipTestHooks::GetPopup(Tip const& control)
    {
        return control ? get_self<TipImpl>(control)->m_popup.get() : nullptr;
    }

    event_token TeachingTipTestHooks::OpenedStatusChanged(Handler const& value) { return onOpenedStatus.add(value); }

    void TeachingTipTestHooks::OpenedStatusChanged(event_token const& token) noexcept { onOpenedStatus.remove(token); }

    event_token TeachingTipTestHooks::IdleStatusChanged(Handler const& value) { return onIdleStatus.add(value); }

    void TeachingTipTestHooks::IdleStatusChanged(event_token const& token) noexcept { onIdleStatus.remove(token); }

    event_token TeachingTipTestHooks::OffsetChanged(Handler const& value) { return onOffset.add(value); }

    void TeachingTipTestHooks::OffsetChanged(event_token const& token) noexcept { onOffset.remove(token); }

    event_token TeachingTipTestHooks::EffectivePlacementChanged(Handler const& value) { return onEffectivePlacement.add(value); }

    void TeachingTipTestHooks::EffectivePlacementChanged(event_token const& token) noexcept { onEffectivePlacement.remove(token); }

    event_token TeachingTipTestHooks::EffectiveHeroContentPlacementChanged(Handler const& value) { return onEffectiveHeroContentPlacement.add(value); }

    void TeachingTipTestHooks::EffectiveHeroContentPlacementChanged(event_token const& token) noexcept { onEffectiveHeroContentPlacement.remove(token); }

    event_token TeachingTipTestHooks::TitleVisibilityChanged(Handler const& value) { return onTitleVisibility.add(value); }

    void TeachingTipTestHooks::TitleVisibilityChanged(event_token const& token) noexcept { onTitleVisibility.remove(token); }

    event_token TeachingTipTestHooks::SubtitleVisibilityChanged(Handler const& value) { return onSubtitleVisibility.add(value); }

    void TeachingTipTestHooks::SubtitleVisibilityChanged(event_token const& token) noexcept { onSubtitleVisibility.remove(token); }
}
