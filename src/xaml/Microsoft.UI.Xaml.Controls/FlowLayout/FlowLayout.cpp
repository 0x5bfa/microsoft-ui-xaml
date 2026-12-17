// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/FlowLayout/FlowLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    FlowLayout::FlowLayout()
    {
        LayoutId(L"FlowLayout");

        UpdateIndexBasedLayoutOrientation(Controls::Orientation::Horizontal);
    }

    void FlowLayout::InitializeForContextCore(
        Controls::VirtualizingLayoutContext const& context)
    {
        auto state = context.LayoutState();
        winrt::com_ptr<FlowLayoutState> flowState = nullptr;
        if (state)
        {
            flowState = GetAsFlowState(state);
        }

        if (!flowState)
        {
            if (state)
            {
                throw winrt::hresult_error(E_FAIL, L"LayoutState must derive from FlowLayoutState.");
            }

            // Custom deriving layouts could potentially be stateful.
            // If that is the case, we will just create the base state required by FlowLayout ourselves.
            flowState = winrt::make_self<FlowLayoutState>();
        }

        flowState->InitializeForContext(context, this);
    }

    void FlowLayout::UninitializeForContextCore(
        Controls::VirtualizingLayoutContext const& context)
    {
        auto flowState = GetAsFlowState(context.LayoutState());
        flowState->UninitializeForContext(context);
    }

    winrt::Windows::Foundation::Size FlowLayout::MeasureOverride(
        Controls::VirtualizingLayoutContext const& context,
        winrt::Windows::Foundation::Size const& availableSize)
    {
        auto desiredSize = GetFlowAlgorithm(context).Measure(
            availableSize,
            context,
            true, /* isWrapping*/
            m_minItemSpacing,
            m_lineSpacing,
            std::numeric_limits<unsigned int>::max() /* maxItemsPerLine */,
            OrientationBasedMeasures::GetScrollOrientation(),
            true /* isVirtualizationEnabled */,
            LayoutId());
        return desiredSize;
    }

    winrt::Windows::Foundation::Size FlowLayout::ArrangeOverride(
        Controls::VirtualizingLayoutContext const& context,
        winrt::Windows::Foundation::Size const& finalSize)
    {
        auto value = GetFlowAlgorithm(context).Arrange(
            finalSize,
            context,
            true, /* isWrapping */
            static_cast<FlowLayoutAlgorithm::LineAlignment>(m_lineAlignment),
            LayoutId());
        return value;
    }

    void FlowLayout::OnItemsChangedCore(
        Controls::VirtualizingLayoutContext const& context,
        winrt::Windows::Foundation::IInspectable const& source,
        Interop::NotifyCollectionChangedEventArgs const& args)
    {
        // The LayoutState can be null when a collection change is raised against a
        // layout that has not been (or is no longer) initialized for this context -
        // for example a stray CollectionChanged delivered to an unloaded ItemsRepeater
        // whose RepeaterLayoutContext can no longer resolve its owner. Guard against it
        // (mirrors StackLayout::OnItemsChangedCore) instead of dereferencing a null state.
        if (auto layoutState = context.LayoutState())
        {
            if (auto flowState = GetAsFlowState(layoutState))
            {
                flowState->FlowAlgorithm().OnItemsSourceChanged(source, args, context);
            }
        }
        // Always invalidate layout to keep the view accurate.
        InvalidateLayout();
    }

    winrt::Windows::Foundation::Size FlowLayout::GetMeasureSize(
        int /*index*/,
        winrt::Windows::Foundation::Size const& availableSize)
    {
        return availableSize;
    }

    winrt::Windows::Foundation::Size FlowLayout::GetProvisionalArrangeSize(
        int /*index*/,
        winrt::Windows::Foundation::Size const& /*measureSize*/,
        winrt::Windows::Foundation::Size const& desiredSize)
    {
        return desiredSize;
    }

    bool FlowLayout::ShouldBreakLine(
        int /*index*/,
        double remainingSpace)
    {
        return remainingSpace < 0;
    }

    Controls::FlowLayoutAnchorInfo FlowLayout::GetAnchorForRealizationRect(
        winrt::Windows::Foundation::Size const& availableSize,
        Controls::VirtualizingLayoutContext const& context)
    {
        int anchorIndex = -1;
        double offset = NAN;

        // Constants
        const int itemsCount = context.ItemCount();
        if (itemsCount > 0)
        {
            const auto realizationRect = context.RealizationRect();
            const auto state = context.LayoutState();
            const auto flowState = GetAsFlowState(state);
            const auto lastExtent = flowState->FlowAlgorithm().LastExtent();

            double averageItemsPerLine = 0;
            const double averageLineSize = GetAverageLineInfo(availableSize, context, flowState, averageItemsPerLine) + m_lineSpacing;
            assert(averageItemsPerLine != 0);

            const double extentMajorSize = MajorSize(lastExtent) == 0 ? (itemsCount / averageItemsPerLine) * averageLineSize : MajorSize(lastExtent);
            if (itemsCount > 0 &&
                MajorSize(realizationRect) > 0 &&
                DoesRealizationWindowOverlapExtent(realizationRect, MinorMajorRect(MinorStart(lastExtent), MajorStart(lastExtent), Minor(availableSize), static_cast<float>(extentMajorSize))))
            {
                const double realizationWindowStartWithinExtent = static_cast<double>(MajorStart(realizationRect)) - static_cast<double>(MajorStart(lastExtent));
                const int lineIndex = averageLineSize > 0 ? static_cast<int>(std::clamp(
                    realizationWindowStartWithinExtent / averageLineSize, 0., double(itemsCount - 1))) : 0;
                anchorIndex = static_cast<int>(std::min(double(itemsCount - 1), lineIndex * averageItemsPerLine));
                offset = lineIndex * averageLineSize + MajorStart(lastExtent);
            }
        }

        return { anchorIndex, offset };
    }

    Controls::FlowLayoutAnchorInfo FlowLayout::GetAnchorForTargetElement(
        int targetIndex,
        winrt::Windows::Foundation::Size const& availableSize,
        Controls::VirtualizingLayoutContext const& context)
    {
        double offset = NAN;
        int index = -1;
        const int itemsCount = context.ItemCount();

        if (targetIndex >= 0 && targetIndex < itemsCount)
        {
            index = targetIndex;
            const auto state = context.LayoutState();
            auto flowState = GetAsFlowState(state);
            double averageItemsPerLine = 0;
            const double averageLineSize = GetAverageLineInfo(availableSize, context, flowState, averageItemsPerLine) + m_lineSpacing;
            const int lineIndex = (int)(targetIndex / averageItemsPerLine);
            offset = lineIndex * averageLineSize + MajorStart(flowState->FlowAlgorithm().LastExtent());
        }

        return { index, offset };
    }

    winrt::Windows::Foundation::Rect FlowLayout::GetExtent(
        winrt::Windows::Foundation::Size const& availableSize,
        Controls::VirtualizingLayoutContext const& context,
        Xaml::UIElement const& firstRealized,
        int firstRealizedItemIndex,
        winrt::Windows::Foundation::Rect const& firstRealizedLayoutBounds,
        Xaml::UIElement const& lastRealized,
        int lastRealizedItemIndex,
        winrt::Windows::Foundation::Rect const& lastRealizedLayoutBounds)
    {
        UNREFERENCED_PARAMETER(lastRealized);

        auto extent = winrt::Windows::Foundation::Rect{};

        const int itemsCount = context.ItemCount();

        if (itemsCount > 0)
        {
            const float availableSizeMinor = Minor(availableSize);
            const auto state = context.LayoutState();
            const auto flowState = GetAsFlowState(state);
            double averageItemsPerLine = 0;
            const double averageLineSize = GetAverageLineInfo(availableSize, context, flowState, averageItemsPerLine) + m_lineSpacing;

            assert(averageItemsPerLine != 0);
            if (firstRealized)
            {
                assert(lastRealized);
                const int linesBeforeFirst = static_cast<int>(firstRealizedItemIndex / averageItemsPerLine);
                const double extentMajorStart = MajorStart(firstRealizedLayoutBounds) - linesBeforeFirst * averageLineSize;
                MajorStart(extent) = static_cast<float>(extentMajorStart);
                const int remainingItems = itemsCount - lastRealizedItemIndex - 1;
                const int remainingLinesAfterLast = static_cast<int>((remainingItems / averageItemsPerLine));
                const double extentMajorSize = static_cast<double>(MajorEnd(lastRealizedLayoutBounds)) - static_cast<double>(MajorStart(extent)) + remainingLinesAfterLast * averageLineSize;
                MajorSize(extent) = static_cast<float>(extentMajorSize);

                // If the available size is infinite, we will have realized all the items in one line.
                // In that case, the extent in the non virtualizing direction should be based on the
                // right/bottom of the last realized element.
                MinorSize(extent) =
                    std::isfinite(availableSizeMinor) ?
                    availableSizeMinor :
                    std::max(0.0f, MinorEnd(lastRealizedLayoutBounds));
            }
            else
            {
                // We dont have anything realized. make an educated guess.
                const int numLines = (int)std::ceil(itemsCount / averageItemsPerLine);
                extent =
                    std::isfinite(availableSizeMinor) ?
                    MinorMajorRect(0, 0, availableSizeMinor, std::max(0.0f, static_cast<float>(numLines * averageLineSize - m_lineSpacing))) :
                    MinorMajorRect(
                        0,
                        0,
                        std::max(0.0f, static_cast<float>((Minor(flowState->SpecialElementDesiredSize()) + m_minItemSpacing) * itemsCount - m_minItemSpacing)),
                        std::max(0.0f, static_cast<float>(averageLineSize - m_lineSpacing)));
            }
        }
        else
        {
            assert(firstRealizedItemIndex == -1);
            assert(lastRealizedItemIndex == -1);
        }

        return extent;
    }

    void FlowLayout::OnElementMeasured(
        Xaml::UIElement const& /*element*/,
        int /*index*/,
        winrt::Windows::Foundation::Size const& /*availableSize*/,
        winrt::Windows::Foundation::Size const& /*measureSize*/,
        winrt::Windows::Foundation::Size const& /*desiredSize*/,
        winrt::Windows::Foundation::Size const& /*provisionalArrangeSize*/,
        Controls::VirtualizingLayoutContext const& /*context*/)
    {
    }

    void FlowLayout::OnLineArranged(
        int startIndex,
        int countInLine,
        double lineSize,
        Controls::VirtualizingLayoutContext const& context)
    {
        const auto flowState = GetAsFlowState(context.LayoutState());
        flowState->OnLineArranged(startIndex, countInLine, lineSize, context);
    }

    winrt::Windows::Foundation::Size FlowLayout::Algorithm_GetMeasureSize(
        int index,
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& /*context*/)
    {
        return overridable().GetMeasureSize(index, availableSize);
    }

    winrt::Windows::Foundation::Size FlowLayout::Algorithm_GetProvisionalArrangeSize(
        int index,
        const winrt::Windows::Foundation::Size& measureSize,
        const winrt::Windows::Foundation::Size& desiredSize,
        const Controls::VirtualizingLayoutContext& /*context*/)
    {
        return overridable().GetProvisionalArrangeSize(index, measureSize, desiredSize);
    }

    bool FlowLayout::Algorithm_ShouldBreakLine(
        int index,
        double remainingSpace)
    {
        return overridable().ShouldBreakLine(index, remainingSpace);
    }

    Controls::FlowLayoutAnchorInfo FlowLayout::Algorithm_GetAnchorForRealizationRect(
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        return overridable().GetAnchorForRealizationRect(availableSize, context);
    }

    Controls::FlowLayoutAnchorInfo FlowLayout::Algorithm_GetAnchorForTargetElement(
        int targetIndex,
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        return overridable().GetAnchorForTargetElement(targetIndex, availableSize, context);
    }

    winrt::Windows::Foundation::Rect FlowLayout::Algorithm_GetExtent(
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context,
        const Xaml::UIElement& firstRealized,
        int firstRealizedItemIndex,
        const winrt::Windows::Foundation::Rect& firstRealizedLayoutBounds,
        const Xaml::UIElement& lastRealized,
        int lastRealizedItemIndex,
        const winrt::Windows::Foundation::Rect& lastRealizedLayoutBounds)
    {
        return overridable().GetExtent(
            availableSize,
            context,
            firstRealized,
            firstRealizedItemIndex,
            firstRealizedLayoutBounds,
            lastRealized,
            lastRealizedItemIndex,
            lastRealizedLayoutBounds);
    }

    void FlowLayout::Algorithm_OnElementMeasured(
        const Xaml::UIElement& element,
        const int index,
        const winrt::Windows::Foundation::Size& availableSize,
        const winrt::Windows::Foundation::Size& measureSize,
        const winrt::Windows::Foundation::Size& desiredSize,
        const winrt::Windows::Foundation::Size& provisionalArrangeSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        overridable().OnElementMeasured(
            element,
            index,
            availableSize,
            measureSize,
            desiredSize,
            provisionalArrangeSize,
            context);
    }

    void FlowLayout::Algorithm_OnLineArranged(
        int startIndex,
        int countInLine,
        double lineSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        return overridable().OnLineArranged(
            startIndex,
            countInLine,
            lineSize,
            context);
    }

    void FlowLayout::Algorithm_SetFlowLayoutAnchorInfoDbg(int index, double offset)
    {
        SetLayoutAnchorInfoDbg(index, offset);
    }

    void FlowLayout::changed(Property const& key)
    {
        DependencyObject::changed(key);
        if (&key == &OrientationDescriptor)
        {
            auto orientation = Orientation();

            //Note: For FlowLayout Vertical Orientation means we have a Horizontal ScrollOrientation. Horizontal Orientation means we have a Vertical ScrollOrientation.
            //i.e. the properties are the inverse of each other.
            const auto scrollOrientation = (orientation == Controls::Orientation::Horizontal) ? ScrollOrientation::Vertical : ScrollOrientation::Horizontal;
            OrientationBasedMeasures::SetScrollOrientation(scrollOrientation);

            UpdateIndexBasedLayoutOrientation(orientation);
        }
        else if (&key == &MinItemSpacingDescriptor)
        {
            m_minItemSpacing = MinItemSpacing();
        }
        else if (&key == &LineSpacingDescriptor)
        {
            m_lineSpacing = LineSpacing();
        }
        else if (&key == &LineAlignmentDescriptor)
        {
            m_lineAlignment = LineAlignment();
        }

        InvalidateLayout();
    }

    double FlowLayout::GetAverageLineInfo(
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context,
        const winrt::com_ptr<FlowLayoutState>& flowState,
        double& avgCountInLine)
    {
        // default to 1 item per line with 0 size
        double avgLineSize = 0;
        avgCountInLine = 1;

        assert(context.ItemCount() > 0);
        if (flowState->TotalLinesMeasured() == 0)
        {
            const auto tmpElement = context.GetOrCreateElementAt(0, Controls::ElementRealizationOptions::ForceCreate | Controls::ElementRealizationOptions::SuppressAutoRecycle);
            const auto desiredSize = flowState->FlowAlgorithm().MeasureElement(tmpElement, 0, availableSize, context);
            context.RecycleElement(tmpElement);

            const auto count = Minor(desiredSize) > 0 ? Minor(availableSize) / Minor(desiredSize) : INFINITY;
            const int estimatedCountInLine = std::isfinite(count) ?
                static_cast<int>(std::clamp(double(count), 1., double(INT_MAX))) : context.ItemCount();
            flowState->OnLineArranged(0, estimatedCountInLine, Major(desiredSize), context);
            flowState->SpecialElementDesiredSize(desiredSize);
        }

        avgCountInLine = std::max(1.0, flowState->TotalItemsPerLine() / flowState->TotalLinesMeasured());
        avgLineSize = round(flowState->TotalLineSize() / flowState->TotalLinesMeasured());

        return avgLineSize;
    }

    void FlowLayout::UpdateIndexBasedLayoutOrientation(const Controls::Orientation& orientation)
    {
        SetIndexBasedLayoutOrientation(orientation == Controls::Orientation::Horizontal ?
            Controls::IndexBasedLayoutOrientation::LeftToRight : Controls::IndexBasedLayoutOrientation::TopToBottom);
    }

    Controls::Orientation FlowLayout::DefaultOrientation() { return Controls::Orientation::Horizontal; }

    void FlowLayout::Algorithm_SetRealizedRange(int first, int last)
    {
        firstRealized = first;
        lastRealized = last;
    }

    winrt::com_ptr<FlowLayoutState> FlowLayout::GetAsFlowState(
            const winrt::Windows::Foundation::IInspectable& state)
    {
        if (!state) return nullptr;
        return winrt::get_self<FlowLayoutState>(state.as<Controls::FlowLayoutState>())->get_strong();
    }

    void FlowLayout::InvalidateLayout()
    {
        InvalidateMeasure();
    }

    FlowLayoutAlgorithm& FlowLayout::GetFlowAlgorithm(
            const Controls::VirtualizingLayoutContext& context)
    {
        return GetAsFlowState(context.LayoutState())->FlowAlgorithm();
    }

    bool FlowLayout::DoesRealizationWindowOverlapExtent(
            const winrt::Windows::Foundation::Rect& realizationWindow,
            const winrt::Windows::Foundation::Rect& extent)
    {
        return MajorEnd(realizationWindow) >= MajorStart(extent) && MajorStart(realizationWindow) <= MajorEnd(extent);
    }
}
