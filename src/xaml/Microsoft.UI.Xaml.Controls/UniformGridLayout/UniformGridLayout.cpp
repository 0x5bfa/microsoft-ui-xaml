// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/UniformGridLayout/UniformGridLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    UniformGridLayout::UniformGridLayout()
    {
        LayoutId(L"UniformGridLayout");

        UpdateIndexBasedLayoutOrientation(Controls::Orientation::Horizontal);
    }

    void UniformGridLayout::InitializeForContextCore(
        Controls::VirtualizingLayoutContext const& context)
    {
        auto state = context.LayoutState();
        winrt::com_ptr<UniformGridLayoutState> gridState = nullptr;
        if (state)
        {
            gridState = GetAsGridState(state);
        }

        if (!gridState)
        {
            if (state)
            {
                throw winrt::hresult_error(E_FAIL, L"LayoutState must derive from UniformGridLayoutState.");
            }

            // Custom deriving layouts could potentially be stateful.
            // If that is the case, we will just create the base state required by UniformGridLayout ourselves.
            gridState = winrt::make_self<UniformGridLayoutState>();
        }

        gridState->InitializeForContext(context, this);
    }

    void UniformGridLayout::UninitializeForContextCore(
        Controls::VirtualizingLayoutContext const& context)
    {
        auto gridState = GetAsGridState(context.LayoutState());
        gridState->UninitializeForContext(context);
    }

    winrt::Windows::Foundation::Size UniformGridLayout::MeasureOverride(
        Controls::VirtualizingLayoutContext const& context,
        winrt::Windows::Foundation::Size const& availableSize)
    {
        // Set the width and height on the grid state. If the user already set them then use the preset.
        // If not, we have to measure the first element and get back a size which we're going to be using for the rest of the items.
        auto gridState = GetAsGridState(context.LayoutState());
        gridState->EnsureElementSize(availableSize, context, m_minItemWidth, m_minItemHeight, m_itemsStretch, Orientation(), MinRowSpacing(), MinColumnSpacing(), m_maximumRowsOrColumns);

        const auto desiredSize = GetFlowAlgorithm(context).Measure(
            availableSize,
            context,
            true, /* isWrapping*/
            MinItemSpacing(),
            LineSpacing(),
            m_maximumRowsOrColumns /* maxItemsPerLine */,
            OrientationBasedMeasures::GetScrollOrientation(),
            true /* isVirtualizationEnabled */,
            LayoutId());

        return { desiredSize.Width, desiredSize.Height };
    }

    winrt::Windows::Foundation::Size UniformGridLayout::ArrangeOverride(
        Controls::VirtualizingLayoutContext const& context,
        winrt::Windows::Foundation::Size const& finalSize)
    {
        const auto value = GetFlowAlgorithm(context).Arrange(
            finalSize,
            context,
            true /* isWrapping */,
            static_cast<FlowLayoutAlgorithm::LineAlignment>(m_itemsJustification),
            LayoutId());

        auto gridState = GetAsGridState(context.LayoutState());
        gridState->InvalidateElementSize();

        return { value.Width, value.Height };
    }

    void UniformGridLayout::OnItemsChangedCore(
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
            if (auto gridState = GetAsGridState(layoutState))
            {
                gridState->FlowAlgorithm().OnItemsSourceChanged(source, args, context);
            }
        }
        // Always invalidate layout to keep the view accurate.
        InvalidateLayout();
    }

    winrt::Windows::Foundation::Size UniformGridLayout::Algorithm_GetMeasureSize(
        int index,
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        const auto gridState = GetAsGridState(context.LayoutState());
        return winrt::Windows::Foundation::Size{ static_cast<float>(gridState->EffectiveItemWidth()),static_cast<float>(gridState->EffectiveItemHeight()) };
    }

    winrt::Windows::Foundation::Size UniformGridLayout::Algorithm_GetProvisionalArrangeSize(
        int /*index*/,
        const winrt::Windows::Foundation::Size& /*measureSize*/,
        const winrt::Windows::Foundation::Size& /*desiredSize*/,
        const Controls::VirtualizingLayoutContext& context)
    {
        const auto gridState = GetAsGridState(context.LayoutState());
        return winrt::Windows::Foundation::Size{ static_cast<float>(gridState->EffectiveItemWidth()),static_cast<float>(gridState->EffectiveItemHeight()) };
    }

    bool UniformGridLayout::Algorithm_ShouldBreakLine(
        int /*index*/,
        double remainingSpace)
    {
        return remainingSpace < 0;
    }

    Controls::FlowLayoutAnchorInfo UniformGridLayout::Algorithm_GetAnchorForRealizationRect(
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        winrt::Windows::Foundation::Rect bounds = winrt::Windows::Foundation::Rect{ NAN, NAN, NAN, NAN };
        int anchorIndex = -1;

        const int itemsCount = context.ItemCount();
        const auto realizationRect = context.RealizationRect();

        if (itemsCount > 0 && MajorSize(realizationRect) > 0)
        {
            const auto gridState = GetAsGridState(context.LayoutState());
            const auto lastExtent = gridState->FlowAlgorithm().LastExtent();
            const unsigned int itemsPerLine = GetItemsPerLine(availableSize, context);
            const float majorSize = GetMajorSize(itemsCount, itemsPerLine, GetMajorItemSizeWithSpacing(context));
            const float realizationWindowStartWithinExtent = MajorStart(realizationRect) - MajorStart(lastExtent);

            if (realizationWindowStartWithinExtent + MajorSize(realizationRect) >= 0.0f && realizationWindowStartWithinExtent <= majorSize)
            {
                const double offset = std::max(0.0f, MajorStart(realizationRect) - MajorStart(lastExtent));
                const auto stride = GetMajorItemSizeWithSpacing(context);
                const double anchorLineIndex = stride > 0 ? std::floor(offset / stride) : 0;
                anchorIndex = static_cast<int>(std::min(double(itemsCount - 1), anchorLineIndex * itemsPerLine));
                bounds = GetLayoutRectForDataIndex(availableSize, anchorIndex, lastExtent, context);
            }
        }

        return { anchorIndex, MajorStart(bounds) };
    }

    Controls::FlowLayoutAnchorInfo UniformGridLayout::Algorithm_GetAnchorForTargetElement(
        int targetIndex,
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        const int count = context.ItemCount();

        if (targetIndex >= 0 && targetIndex < count)
        {
            // The anchor index returned is NOT the first index in the targetIndex's line. It is the targetIndex
            // itself, in order to stay consistent with the ElementManager::DiscardElementsOutsideWindow method
            // which keeps a single element prior to the realization window. If the first index in the targetIndex's
            // line were used as the anchor, it would be discarded and re-recreated in an infinite loop.
            const auto gridState = GetAsGridState(context.LayoutState());
            const double offset = MajorStart(GetLayoutRectForDataIndex(availableSize, targetIndex, gridState->FlowAlgorithm().LastExtent(), context));

            return { targetIndex, offset };
        }

        return { -1, NAN };
    }

    winrt::Windows::Foundation::Rect UniformGridLayout::Algorithm_GetExtent(
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context,
        const Xaml::UIElement& firstRealized,
        int firstRealizedItemIndex,
        const winrt::Windows::Foundation::Rect& firstRealizedLayoutBounds,
        const Xaml::UIElement& lastRealized,
        int lastRealizedItemIndex,
        const winrt::Windows::Foundation::Rect& lastRealizedLayoutBounds)
    {
        UNREFERENCED_PARAMETER(lastRealized);

        auto extent = winrt::Windows::Foundation::Rect{};

        // Constants
        const int itemsCount = context.ItemCount();
        const float availableSizeMinor = Minor(availableSize);
        const auto itemsPerLine = std::isfinite(availableSizeMinor) ?
            GetItemsPerLine(availableSize, context) :
            std::min(std::max(1u, m_maximumRowsOrColumns), static_cast<unsigned int>(std::max(1, itemsCount)));
        const float lineSize = GetMajorItemSizeWithSpacing(context);

        if (itemsCount > 0)
        {
            // Only use all of the space if item stretch is fill, otherwise size layout according to items placed
            MinorSize(extent) =
                std::isfinite(availableSizeMinor) && m_itemsStretch == Controls::UniformGridLayoutItemsStretch::Fill ?
                availableSizeMinor :
                std::max(0.0f, itemsPerLine * GetMinorItemSizeWithSpacing(context) - static_cast<float>(MinItemSpacing()));
            MajorSize(extent) = GetMajorSize(itemsCount, itemsPerLine, lineSize);

            if (firstRealized)
            {
                assert(lastRealized);

                MajorStart(extent) = MajorStart(firstRealizedLayoutBounds) - (firstRealizedItemIndex / itemsPerLine) * lineSize;
                const int remainingItemsOnLastRealizedLine = std::min(itemsCount - lastRealizedItemIndex - 1, static_cast<int>(itemsPerLine - ((lastRealizedItemIndex + 1) % itemsPerLine)));
                const int remainingItems = itemsCount - lastRealizedItemIndex - 1 - remainingItemsOnLastRealizedLine;
                const float remainingItemsMajorSize = GetMajorSize(remainingItems, itemsPerLine, lineSize);
                MajorSize(extent) = MajorEnd(lastRealizedLayoutBounds) - MajorStart(extent) + (remainingItemsMajorSize > 0.0f ? (static_cast<float>(LineSpacing()) + remainingItemsMajorSize) : 0.0f);
            }
            else
            {
            }
        }
        else
        {
            assert(firstRealizedItemIndex == -1);
            assert(lastRealizedItemIndex == -1);
        }

        return extent;
    }

    void UniformGridLayout::Algorithm_SetFlowLayoutAnchorInfoDbg(int index, double offset)
    {
        SetLayoutAnchorInfoDbg(index, offset);
    }

    void UniformGridLayout::changed(Property const& key)
    {
        DependencyObject::changed(key);
        if (&key == &OrientationDescriptor)
        {
            auto orientation = Orientation();

            //Note: For UniformGridLayout Vertical Orientation means we have a Horizontal ScrollOrientation. Horizontal Orientation means we have a Vertical ScrollOrientation.
            //i.e. the properties are the inverse of each other.
            const auto scrollOrientation = (orientation == Controls::Orientation::Horizontal) ? ScrollOrientation::Vertical : ScrollOrientation::Horizontal;
            OrientationBasedMeasures::SetScrollOrientation(scrollOrientation);

            UpdateIndexBasedLayoutOrientation(orientation);
        }
        else if (&key == &MinColumnSpacingDescriptor)
        {
            m_minColumnSpacing = MinColumnSpacing();
        }
        else if (&key == &MinRowSpacingDescriptor)
        {
            m_minRowSpacing = MinRowSpacing();
        }
        else if (&key == &ItemsJustificationDescriptor)
        {
            m_itemsJustification = ItemsJustification();
        }
        else if (&key == &ItemsStretchDescriptor)
        {
            m_itemsStretch = ItemsStretch();
        }
        else if (&key == &MinItemWidthDescriptor)
        {
            m_minItemWidth = MinItemWidth();
        }
        else if (&key == &MinItemHeightDescriptor)
        {
            m_minItemHeight = MinItemHeight();
        }
        else if (&key == &MaximumRowsOrColumnsDescriptor)
        {
            m_maximumRowsOrColumns = static_cast<unsigned int>(MaximumRowsOrColumns());
        }

        InvalidateLayout();
    }

    unsigned int UniformGridLayout::GetItemsPerLine(
        winrt::Windows::Foundation::Size const& availableSize,
        Controls::VirtualizingLayoutContext const& context)
    {
        const float availableSizeMinor = Minor(availableSize);
        const unsigned int maximumRowsOrColumns = std::max(1u, m_maximumRowsOrColumns);

        if (std::isfinite(availableSizeMinor))
        {
            // Collapsed items can have zero stride. Do not convert infinity
            // to an unsigned integer, or allow an empty line at a narrow width.
            const auto stride = GetMinorItemSizeWithSpacing(context);
            if (stride <= 0) return std::min(maximumRowsOrColumns, static_cast<unsigned int>(std::max(1, context.ItemCount())));
            return static_cast<unsigned int>(std::clamp(
                (availableSizeMinor + MinItemSpacing()) / stride, 1., double(maximumRowsOrColumns)));
        }

        return maximumRowsOrColumns;
    }

    float UniformGridLayout::GetMajorSize(
        int itemsCount,
        unsigned int itemsPerLine,
        float majorItemSizeWithSpacing)
    {
        assert(itemsPerLine > 0);

        const int fullLinesCount = itemsCount / itemsPerLine;
        const int partialLineCount = (itemsCount % itemsPerLine) == 0 ? 0 : 1;
        const int totalLinesCount = fullLinesCount + partialLineCount;

        if (totalLinesCount > 0)
        {
            return totalLinesCount * majorItemSizeWithSpacing - static_cast<float>(LineSpacing());
        }

        return 0.0f;
    }

    float UniformGridLayout::GetMinorItemSizeWithSpacing(
        Controls::VirtualizingLayoutContext const& context)
    {
        const auto minItemSpacing = MinItemSpacing();
        const auto gridState = GetAsGridState(context.LayoutState());
        return GetScrollOrientation() == ScrollOrientation::Vertical ?
            static_cast<float>(gridState->EffectiveItemWidth() + minItemSpacing) :
            static_cast<float>(gridState->EffectiveItemHeight() + minItemSpacing);
    }

    float UniformGridLayout::GetMajorItemSizeWithSpacing(
        Controls::VirtualizingLayoutContext const& context)
    {
        const auto lineSpacing = LineSpacing();
        const auto gridState = GetAsGridState(context.LayoutState());
        return GetScrollOrientation() == ScrollOrientation::Vertical ?
            static_cast<float>(gridState->EffectiveItemHeight() + lineSpacing) :
            static_cast<float>(gridState->EffectiveItemWidth() + lineSpacing);
    }

    winrt::Windows::Foundation::Rect UniformGridLayout::GetLayoutRectForDataIndex(
        const winrt::Windows::Foundation::Size& availableSize,
        int index,
        const winrt::Windows::Foundation::Rect& lastExtent,
        const Controls::VirtualizingLayoutContext& context)
    {
        const unsigned int itemsPerLine = GetItemsPerLine(availableSize, context);
        const int lineIndex = index / itemsPerLine;
        const int indexInLine = index - (lineIndex * itemsPerLine);

        const auto gridState = GetAsGridState(context.LayoutState());
        const winrt::Windows::Foundation::Rect bounds = MinorMajorRect(
            indexInLine * GetMinorItemSizeWithSpacing(context) + MinorStart(lastExtent),
            lineIndex * GetMajorItemSizeWithSpacing(context) + MajorStart(lastExtent),
            GetScrollOrientation() == ScrollOrientation::Vertical ? static_cast<float>(gridState->EffectiveItemWidth()) : static_cast<float>(gridState->EffectiveItemHeight()),
            GetScrollOrientation() == ScrollOrientation::Vertical ? static_cast<float>(gridState->EffectiveItemHeight()) : static_cast<float>(gridState->EffectiveItemWidth()));

        return bounds;
    }

    void UniformGridLayout::UpdateIndexBasedLayoutOrientation(
        const Controls::Orientation& orientation)
    {
        SetIndexBasedLayoutOrientation(orientation == Controls::Orientation::Horizontal ?
            Controls::IndexBasedLayoutOrientation::LeftToRight : Controls::IndexBasedLayoutOrientation::TopToBottom);
    }

    Controls::Orientation UniformGridLayout::DefaultOrientation() { return Controls::Orientation::Horizontal; }

    int32_t UniformGridLayout::DefaultMaximumRowsOrColumns() { return -1; }

    void UniformGridLayout::Algorithm_OnElementMeasured(
            const Xaml::UIElement& /*element*/,
            int /*index*/,
            const winrt::Windows::Foundation::Size& /*availableSize*/,
            const winrt::Windows::Foundation::Size& /*measureSize*/,
            const winrt::Windows::Foundation::Size& /*desiredSize*/,
            const winrt::Windows::Foundation::Size& /*provisionalArrangeSize*/,
            const Controls::VirtualizingLayoutContext& /*context*/) {}

    void UniformGridLayout::Algorithm_OnLineArranged(
            int /*startIndex*/,
            int /*countInLine*/,
            double /*lineSize*/,
            const Controls::VirtualizingLayoutContext& /*context*/) {}

    void UniformGridLayout::Algorithm_OnLayoutRoundFactorChanged(
            const Controls::VirtualizingLayoutContext& /*context*/) {}

    void UniformGridLayout::Algorithm_SetRealizedRange(int first, int last)
    {
        firstRealized = first;
        lastRealized = last;
    }

    winrt::com_ptr<UniformGridLayoutState> UniformGridLayout::GetAsGridState(
            const winrt::Windows::Foundation::IInspectable& state)
    {
        if (!state) return nullptr;
        return winrt::get_self<UniformGridLayoutState>(state.as<Controls::UniformGridLayoutState>())->get_strong();
    }

    FlowLayoutAlgorithm& UniformGridLayout::GetFlowAlgorithm(
            const Controls::VirtualizingLayoutContext& context)
    {
        return GetAsGridState(context.LayoutState())->FlowAlgorithm();
    }

    void UniformGridLayout::InvalidateLayout()
    {
        Layout::InvalidateMeasure();
    }

    double UniformGridLayout::LineSpacing()
    {
        return Orientation() == Controls::Orientation::Horizontal ? m_minRowSpacing: m_minColumnSpacing;
    }

    double UniformGridLayout::MinItemSpacing()
    {
        return Orientation() == Controls::Orientation::Horizontal ? m_minColumnSpacing: m_minRowSpacing;
    }
}
