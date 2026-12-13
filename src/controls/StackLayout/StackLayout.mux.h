// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "controls/StackLayoutState/StackLayoutState.mux.h"
#include "Controls.StackLayout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct StackLayout : generated::StackLayoutT<StackLayout>, IFlowLayoutAlgorithmDelegates, OrientationBasedMeasures
    {
        StackLayout();
        static auto DefaultOrientation() { return Controls::Orientation::Vertical; }
        static bool DefaultIsVirtualizationEnabled() { return true; }
    #ifndef MUX_PRERELEASE
        bool IsVirtualizationEnabled() { return true; }
    #endif

        void InitializeForContextCore(
            Controls::VirtualizingLayoutContext const& context) override;
        void UninitializeForContextCore(
            Controls::VirtualizingLayoutContext const& context) override;
        winrt::Windows::Foundation::Size MeasureOverride(
            Controls::VirtualizingLayoutContext const& context,
            winrt::Windows::Foundation::Size const& availableSize) override;
        winrt::Windows::Foundation::Size ArrangeOverride(
            Controls::VirtualizingLayoutContext const& context,
            winrt::Windows::Foundation::Size const& finalSize) override;
        void OnItemsChangedCore(
            Controls::VirtualizingLayoutContext const& context,
            winrt::Windows::Foundation::IInspectable const& source,
            Interop::NotifyCollectionChangedEventArgs const& args) override;

        Controls::FlowLayoutAnchorInfo GetAnchorForRealizationRect(
            winrt::Windows::Foundation::Size const& availableSize,
            Controls::VirtualizingLayoutContext const& context);

        winrt::Windows::Foundation::Rect GetExtent(
            winrt::Windows::Foundation::Size const& availableSize,
            Controls::VirtualizingLayoutContext const& context,
            Xaml::UIElement const& firstRealized,
            int firstRealizedItemIndex,
            winrt::Windows::Foundation::Rect const& firstRealizedLayoutBounds,
            Xaml::UIElement const& lastRealized,
            int lastRealizedItemIndex,
            winrt::Windows::Foundation::Rect const& lastRealizedLayoutBounds);

        void OnElementMeasured(
            Xaml::UIElement const& element,
            int index,
            winrt::Windows::Foundation::Size const& availableSize,
            winrt::Windows::Foundation::Size const& measureSize,
            winrt::Windows::Foundation::Size const& desiredSize,
            winrt::Windows::Foundation::Size const& provisionalArrangeSize,
            Controls::VirtualizingLayoutContext const& context);

        winrt::Windows::Foundation::Size Algorithm_GetMeasureSize(
            int index,
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context) override;
        winrt::Windows::Foundation::Size Algorithm_GetProvisionalArrangeSize(
            int index,
            const winrt::Windows::Foundation::Size& measureSize,
            const winrt::Windows::Foundation::Size& desiredSize,
            const Controls::VirtualizingLayoutContext& context) override;
        bool Algorithm_ShouldBreakLine(
            int index,
            double remainingSpace) override;
        Controls::FlowLayoutAnchorInfo Algorithm_GetAnchorForRealizationRect(
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context) override;
        Controls::FlowLayoutAnchorInfo Algorithm_GetAnchorForTargetElement(
            int targetIndex,
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context) override;
        winrt::Windows::Foundation::Rect Algorithm_GetExtent(
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context,
            const Xaml::UIElement& firstRealized,
            int firstRealizedItemIndex,
            const winrt::Windows::Foundation::Rect& firstRealizedLayoutBounds,
            const Xaml::UIElement& lastRealized,
            int lastRealizedItemIndex,
            const winrt::Windows::Foundation::Rect& lastRealizedLayoutBounds) override;
        void Algorithm_OnElementMeasured(
            const Xaml::UIElement& element,
            int index,
            const winrt::Windows::Foundation::Size& availableSize,
            const winrt::Windows::Foundation::Size& measureSize,
            const winrt::Windows::Foundation::Size& desiredSize,
            const winrt::Windows::Foundation::Size& provisionalArrangeSize,
            const Controls::VirtualizingLayoutContext& context) override;
        void Algorithm_OnLineArranged(
            int /*startIndex*/,
            int /*countInLine*/,
            double /*lineSize*/,
            const Controls::VirtualizingLayoutContext& /*context*/) override {}
        void Algorithm_OnLayoutRoundFactorChanged(
            const Controls::VirtualizingLayoutContext& context) override;

        void Algorithm_SetRealizedRange(int first, int last) override
        {
            firstRealized = first;
            lastRealized = last;
        }
        void Algorithm_SetFlowLayoutAnchorInfoDbg(
            int index,
            double offset) override;

        void changed(Property const& key) override;

    private:
        double GetAverageElementSize(
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context,
            const winrt::com_ptr<StackLayoutState>& stackState);

        winrt::com_ptr<StackLayoutState> GetAsStackState(const winrt::Windows::Foundation::IInspectable& state)
        {
            if (!state) return nullptr;
            return winrt::get_self<StackLayoutState>(state.as<Controls::StackLayoutState>())->get_strong();
        }

        void InvalidateLayout()
        {
            Layout::InvalidateMeasure();
        }

        FlowLayoutAlgorithm& GetFlowAlgorithm(const Controls::VirtualizingLayoutContext& context)
        {
            return GetAsStackState(context.LayoutState())->FlowAlgorithm();
        }

        void UpdateIndexBasedLayoutOrientation(const Controls::Orientation& orientation);

        // Fields
        double m_itemSpacing{};

        // !!! WARNING !!!
        // Any storage here needs to be related to layout configuration.
        // layout specific state needs to be stored in StackLayoutState.
    };
}
