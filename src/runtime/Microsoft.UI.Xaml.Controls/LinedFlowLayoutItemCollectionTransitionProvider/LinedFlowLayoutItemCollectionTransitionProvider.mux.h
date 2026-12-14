// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollectionTransitionProvider/ItemCollectionTransitionProvider.mux.h"
#include "Controls.LinedFlowLayoutItemCollectionTransitionProvider.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct LinedFlowLayoutItemCollectionTransitionProvider :
        LinedFlowLayoutItemCollectionTransitionProviderT<LinedFlowLayoutItemCollectionTransitionProvider, ItemCollectionTransitionProvider>
    {
        void StartTransitions(winrt::Windows::Foundation::Collections::IVector<Controls::ItemCollectionTransition> const& transitions) override;

        bool ShouldAnimateCore(Controls::ItemCollectionTransition const& transition) override;

    private:
        void StartAddTransitions(std::vector<Controls::ItemCollectionTransition> const& transitions, bool hasRemoveTransitions, bool hasMoveTransitions);
        void StartRemoveTransitions(std::vector<Controls::ItemCollectionTransition> const& transitions, bool hasAddAnimations);
        void StartMoveTransitions(std::vector<Controls::ItemCollectionTransition> const& transitions, bool hasRemoveTransitions);

        void SlideIn(UI::Composition::CompositionAnimationGroup const& group, UI::Composition::Compositor const& compositor, std::chrono::milliseconds const& delay);
        void ScaleIn(UI::Composition::CompositionAnimationGroup const& group, UI::Composition::Compositor const& compositor, std::chrono::milliseconds const& delay, bool presetInitialValue = false);
        void ScaleOut(UI::Composition::CompositionAnimationGroup const& group, UI::Composition::Compositor const& compositor, std::chrono::milliseconds const& delay, bool presetInitialValue = false);
        void Translate(UI::Composition::CompositionAnimationGroup const& group, UI::Composition::Compositor const& compositor, winrt::Windows::Foundation::Rect const& from, winrt::Windows::Foundation::Rect const& to, std::chrono::milliseconds const& delay, bool presetInitialValue = false);

        static winrt::Windows::Foundation::Numerics::float3 GetCenterPoint(Xaml::UIElement const& element);
        UI::Composition::CubicBezierEasingFunction GetEaseInFunction(UI::Composition::Compositor const& compositor);
        UI::Composition::CubicBezierEasingFunction GetEaseOutFunction(UI::Composition::Compositor const& compositor);
        void StartAnimationGroup(UI::Composition::Visual const& visual, UI::Composition::CompositionAnimationGroup const& animationGroup);

        const float Epsilon = 0.001f;

        const std::chrono::milliseconds QuickAnimationDuration = std::chrono::milliseconds(167);
        const std::chrono::milliseconds DefaultAnimationDuration = std::chrono::milliseconds(250);

        const float SlideInDistance = 100.0f;

        const winrt::Windows::Foundation::Numerics::float3 ScaleVisible{ 1.0f, 1.0f, 1.0f };
        const winrt::Windows::Foundation::Numerics::float3 ScaleCollapsed{ 0.0f, 0.0f, 1.0f };

        winrt::Windows::Foundation::Collections::IMap<UI::Composition::Visual, UI::Composition::CompositionAnimationGroup> m_currentAnimationGroupByVisual{ winrt::single_threaded_map<UI::Composition::Visual, UI::Composition::CompositionAnimationGroup>() };
        winrt::Windows::Foundation::Collections::IMap<UI::Composition::Visual, UI::Composition::InsetClip> m_clipByVisual{ winrt::single_threaded_map<UI::Composition::Visual, UI::Composition::InsetClip>() };

        UI::Composition::CubicBezierEasingFunction m_easeInFunction{ nullptr };
        UI::Composition::CubicBezierEasingFunction m_easeOutFunction{ nullptr };
    };
}
