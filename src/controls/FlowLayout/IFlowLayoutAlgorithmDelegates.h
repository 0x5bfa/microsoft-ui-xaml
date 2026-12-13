// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once


namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    class IFlowLayoutAlgorithmDelegates
    {
    public:
        virtual ~IFlowLayoutAlgorithmDelegates() = default;

        virtual winrt::Windows::Foundation::Size Algorithm_GetMeasureSize(
            int index,
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context) = 0;
        virtual winrt::Windows::Foundation::Size Algorithm_GetProvisionalArrangeSize(
            int index,
            const winrt::Windows::Foundation::Size& measureSize,
            const winrt::Windows::Foundation::Size& desiredSize,
            const Controls::VirtualizingLayoutContext& context) = 0;
        virtual bool Algorithm_ShouldBreakLine(
            int index,
            double remainingSpace) = 0;
        virtual Controls::FlowLayoutAnchorInfo Algorithm_GetAnchorForRealizationRect(
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context) = 0;
        virtual Controls::FlowLayoutAnchorInfo Algorithm_GetAnchorForTargetElement(
            int targetIndex,
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context) = 0;
        virtual winrt::Windows::Foundation::Rect Algorithm_GetExtent(
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context,
            const Xaml::UIElement& firstRealized,
            int firstRealizedItemIndex,
            const winrt::Windows::Foundation::Rect& firstRealizedLayoutBounds,
            const Xaml::UIElement& lastRealized,
            int lastRealizedItemIndex,
            const winrt::Windows::Foundation::Rect& lastRealizedLayoutBounds) = 0;
        virtual void Algorithm_OnElementMeasured(
            const Xaml::UIElement& element,
            int index,
            const winrt::Windows::Foundation::Size& availableSize,
            const winrt::Windows::Foundation::Size& measureSize,
            const winrt::Windows::Foundation::Size& desiredSize,
            const winrt::Windows::Foundation::Size& provisionalArrangeSize,
            const Controls::VirtualizingLayoutContext& context) = 0;
        virtual void Algorithm_OnLineArranged(
            int startIndex,
            int countInLine,
            double lineSize,
            const Controls::VirtualizingLayoutContext& context) = 0;
        virtual void Algorithm_OnLayoutRoundFactorChanged(
            const Controls::VirtualizingLayoutContext& context) = 0;

        virtual void Algorithm_SetRealizedRange(int first, int last) = 0;
        virtual void Algorithm_SetFlowLayoutAnchorInfoDbg(
            int index,
            double offset) = 0;
    };
}
