// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ElementManager.h"
#include "IFlowLayoutAlgorithmDelegates.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    class FlowLayoutAlgorithm : OrientationBasedMeasures
    {
    public:
        // Types
        enum class LineAlignment
        {
            Start,
            Center,
            End,
            SpaceAround,
            SpaceBetween,
            SpaceEvenly
        };

        FlowLayoutAlgorithm(mux::runtime::Lifetime& owner) :
            m_elementManager(owner),
            m_context(owner)
        { }

        // Methods
        winrt::Windows::Foundation::Rect LastExtent() const { return m_lastExtent; }

        void InitializeForContext(
            const Controls::VirtualizingLayoutContext& context,
            IFlowLayoutAlgorithmDelegates* callbacks);
        void UninitializeForContext(
            const Controls::VirtualizingLayoutContext& context);

        winrt::Windows::Foundation::Size Measure(
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context,
            bool isWrapping,
            double minItemSpacing,
            double lineSpacing,
            unsigned int maxItemsPerLine,
            const ScrollOrientation& orientation,
            const bool isVirtualizationEnabled,
            const std::wstring_view& layoutId);
        winrt::Windows::Foundation::Size Arrange(
            const winrt::Windows::Foundation::Size& finalSize,
            const Controls::VirtualizingLayoutContext& context,
            bool isWrapping,
            FlowLayoutAlgorithm::LineAlignment lineAlignment,
            const std::wstring_view& layoutId);
        void OnItemsSourceChanged(
            const winrt::Windows::Foundation::IInspectable& source,
            Interop::NotifyCollectionChangedEventArgs const& args,
            const Controls::IVirtualizingLayoutContext& context);

        winrt::Windows::Foundation::Size MeasureElement(
            const Xaml::UIElement& element,
            int index,
            const winrt::Windows::Foundation::Size& availableSize,
            const Controls::VirtualizingLayoutContext& context);

        Xaml::UIElement GetElementIfRealized(
            int dataIndex);

    private:
        // Types
        enum class GenerateDirection
        {
            Forward,
            Backward
        };

        // Methods

        int GetAnchorIndex(
            const winrt::Windows::Foundation::Size& availableSize,
            bool isWrapping,
            double minItemSpacing,
            const bool isVirtualizationEnabled,
            const std::wstring_view& layoutId);
        void Generate(
            GenerateDirection direction,
            int anchorIndex,
            const winrt::Windows::Foundation::Size& availableSize,
            bool isWrapping,
            double minItemSpacing,
            double lineSpacing,
            unsigned int maxItemsPerLine,
            const bool isVirtualizationEnabled,
            const std::wstring_view& layoutId);
        void MakeAnchor(
            const Controls::VirtualizingLayoutContext& context,
            int index,
            const winrt::Windows::Foundation::Size& availableSize);
        bool IsReflowRequired() const;
        bool ShouldContinueFillingUpSpace(
            int index,
            GenerateDirection direction);
        winrt::Windows::Foundation::Rect EstimateExtent(
            const winrt::Windows::Foundation::Size& availableSize,
            const std::wstring_view& layoutId);
        winrt::Windows::Foundation::Rect LayoutRound(
            const winrt::Windows::Foundation::Rect& value) const;
        void EvaluateLayoutRoundFactor(
            const Controls::VirtualizingLayoutContext& context,
            const Xaml::UIElement& element);
        void RaiseLineArranged();

        void ArrangeVirtualizingLayout(
            const winrt::Windows::Foundation::Size& finalSize,
            FlowLayoutAlgorithm::LineAlignment lineAlignment,
            bool isWrapping,
            const std::wstring_view& layoutId);
        void PerformLineAlignment(
            int lineStartIndex,
            int countInLine,
            float spaceAtLineStart,
            float spaceAtLineEnd,
            float lineSize,
            FlowLayoutAlgorithm::LineAlignment lineAlignment,
            bool isWrapping,
            const winrt::Windows::Foundation::Size& finalSize,
            const std::wstring_view& layoutId);

        winrt::Windows::Foundation::Rect RealizationRect();
        void SetLayoutOrigin();
        bool IsVirtualizingContext();

        // Fields

        ElementManager m_elementManager;
        winrt::Windows::Foundation::Size m_lastAvailableSize{};
        double m_lastItemSpacing{};
        double m_layoutRoundFactor{};
        bool m_collectionChangePending{};
        mux::runtime::tracker_ref<Controls::VirtualizingLayoutContext> m_context;
        IFlowLayoutAlgorithmDelegates* m_algorithmCallbacks{ nullptr };
        winrt::Windows::Foundation::Rect m_lastExtent{};
        int m_firstRealizedDataIndexInsideRealizationWindow{ -1 };
        int m_lastRealizedDataIndexInsideRealizationWindow{ -1 };

        // If the scroll orientation is the same as the folow orientation
        // we will only have one line since we will never wrap. In that case
        // we do not want to align the line. We could potentially switch the
        // meaning of line alignment in this case, but I'll hold off on that
        // feature until someone asks for it - This is not a common scenario
        // anyway.
        bool m_scrollOrientationSameAsFlow{ false };
    };
}
