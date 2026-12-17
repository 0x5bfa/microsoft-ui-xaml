// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.h"
#include "Microsoft.UI.Private.Controls.ScrollPresenterTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ScrollPresenterTestHooks : ScrollPresenterTestHooksT<ScrollPresenterTestHooks>
    {
        using View = Xaml::Controls::Primitives::ScrollPresenter;
        using Presenter = Xaml::Controls::Primitives::implementation::ScrollPresenter;
        using Flag = winrt::Windows::Foundation::IReference<bool>;
        using Point = winrt::Windows::Foundation::Numerics::float2;
        using Color = winrt::Windows::UI::Color;
        using Snap = Xaml::Controls::Primitives::SnapPointBase;
        using ScrollPoint = Xaml::Controls::Primitives::ScrollSnapPointBase;
        using ZoomPoint = Xaml::Controls::Primitives::ZoomSnapPointBase;
        using Result = Controls::ScrollPresenterViewChangeResult;
        template<class T> using Handler = winrt::Windows::Foundation::TypedEventHandler<View, T>;
        struct Timing
        {
            int32_t unit, minimum, maximum;
            std::chrono::milliseconds duration(double distance) const
            {
                auto ms = std::floor(distance) * unit;
                return std::chrono::milliseconds(int64_t(std::clamp(ms, double(minimum), double(maximum))));
            }
        };
        inline static Timing offsets{ 5, 50, 1000 }, zoom{ 250, 50, 1000 };
        static Flag IsAnimationsEnabledOverride();
        static void IsAnimationsEnabledOverride(Flag const& value);
        static bool AreAnchorNotificationsRaised();
        static void AreAnchorNotificationsRaised(bool value);
        static bool AreInteractionSourcesNotificationsRaised();
        static void AreInteractionSourcesNotificationsRaised(bool value);
        static bool AreExpressionAnimationStatusNotificationsRaised();
        static void AreExpressionAnimationStatusNotificationsRaised(bool value);
        static void GetOffsetsChangeVelocityParameters(int32_t& unit, int32_t& minimum, int32_t& maximum);
        static void SetOffsetsChangeVelocityParameters(int32_t unit, int32_t minimum, int32_t maximum);
        static void GetZoomFactorChangeVelocityParameters(int32_t& unit, int32_t& minimum, int32_t& maximum);
        static void SetZoomFactorChangeVelocityParameters(int32_t unit, int32_t minimum, int32_t maximum);
        static void GetContentLayoutOffsetX(View const& view, float& offset);
        static void SetContentLayoutOffsetX(View const& view, float offset);
        static void GetContentLayoutOffsetY(View const& view, float& offset);
        static void SetContentLayoutOffsetY(View const& view, float offset);
        static hstring GetTransformExpressionAnimationExpression(View const& view);
        static void SetTransformExpressionAnimationExpression(View const& view, hstring const& expression);
        static hstring GetMinPositionExpressionAnimationExpression(View const& view);
        static void SetMinPositionExpressionAnimationExpression(View const& view, hstring const& expression);
        static hstring GetMaxPositionExpressionAnimationExpression(View const& view);
        static void SetMaxPositionExpressionAnimationExpression(View const& view, hstring const& expression);
        static Point GetArrangeRenderSizesDelta(View const& view);
        static Point GetPosition(View const& view);
        static Point GetMinPosition(View const& view);
        static Point GetMaxPosition(View const& view);
        static void SetMinPosition(View const& view, Point const& value);
        static void SetMaxPosition(View const& view, Point const& value);
        static Result GetScrollCompletedResult(Xaml::Controls::ScrollingScrollCompletedEventArgs const&);
        static Result GetZoomCompletedResult(Xaml::Controls::ScrollingZoomCompletedEventArgs const&);
        static Presenter::ScrollPoints GetConsolidatedHorizontalScrollSnapPoints(View const&);
        static Point GetHorizontalSnapPointActualApplicableZone(View const&, ScrollPoint const&);
        static int32_t GetHorizontalSnapPointCombinationCount(View const&, ScrollPoint const&);
        static Presenter::ScrollPoints GetConsolidatedVerticalScrollSnapPoints(View const&);
        static Point GetVerticalSnapPointActualApplicableZone(View const&, ScrollPoint const&);
        static int32_t GetVerticalSnapPointCombinationCount(View const&, ScrollPoint const&);
        static Presenter::ZoomPoints GetConsolidatedZoomSnapPoints(View const&);
        static Point GetZoomSnapPointActualApplicableZone(View const&, ZoomPoint const&);
        static int32_t GetZoomSnapPointCombinationCount(View const&, ZoomPoint const&);
        static Color GetSnapPointVisualizationColor(Snap const&);
        static void SetSnapPointVisualizationColor(Snap const&, Color const&);
        using AnchorEvaluatedHandler = Handler<Controls::ScrollPresenterTestHooksAnchorEvaluatedEventArgs>;
        static event_token AnchorEvaluated(AnchorEvaluatedHandler const& handler);
        static void AnchorEvaluated(event_token const& token) noexcept;
        inline static event<AnchorEvaluatedHandler> onAnchorEvaluated;
        using InteractionSourcesChangedHandler = Handler<Controls::ScrollPresenterTestHooksInteractionSourcesChangedEventArgs>;
        static event_token InteractionSourcesChanged(InteractionSourcesChangedHandler const& handler);
        static void InteractionSourcesChanged(event_token const& token) noexcept;
        inline static event<InteractionSourcesChangedHandler> onInteractionSourcesChanged;
        using ExpressionAnimationStatusChangedHandler = Handler<Controls::ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs>;
        static event_token ExpressionAnimationStatusChanged(ExpressionAnimationStatusChangedHandler const& handler);
        static void ExpressionAnimationStatusChanged(event_token const& token) noexcept;
        inline static event<ExpressionAnimationStatusChangedHandler> onExpressionAnimationStatusChanged;
        using ContentLayoutOffsetXChangedHandler = Handler<winrt::Windows::Foundation::IInspectable>;
        static event_token ContentLayoutOffsetXChanged(ContentLayoutOffsetXChangedHandler const& handler);
        static void ContentLayoutOffsetXChanged(event_token const& token) noexcept;
        inline static event<ContentLayoutOffsetXChangedHandler> onContentLayoutOffsetXChanged;
        using ContentLayoutOffsetYChangedHandler = Handler<winrt::Windows::Foundation::IInspectable>;
        static event_token ContentLayoutOffsetYChanged(ContentLayoutOffsetYChangedHandler const& handler);
        static void ContentLayoutOffsetYChanged(event_token const& token) noexcept;
        inline static event<ContentLayoutOffsetYChangedHandler> onContentLayoutOffsetYChanged;
        static void anchor(View const&, Xaml::UIElement const&, double, double);
        static void sources(View const&);
        static void expression(View const&, bool started, hstring const& name);

    private:
        inline static bool reportAnchor{}, reportInteractionSources{}, reportExpressionAnimationStatus{};
        inline static Flag animations{ nullptr };
    };
}
