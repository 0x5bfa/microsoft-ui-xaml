// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/StackLayout/StackLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    StackLayout::StackLayout()
    {
        LayoutId(L"StackLayout");

        UpdateIndexBasedLayoutOrientation(Controls::Orientation::Vertical);
    }

    void StackLayout::InitializeForContextCore(
        Controls::VirtualizingLayoutContext const& context)
    {
        auto state = context.LayoutState();
        winrt::com_ptr<StackLayoutState> stackState = nullptr;
        if (state)
        {
            stackState = GetAsStackState(state);
        }

        if (!stackState)
        {
            if (state)
            {
                throw winrt::hresult_error(E_FAIL, L"LayoutState must derive from StackLayoutState.");
            }

            // Custom deriving layouts could potentially be stateful.
            // If that is the case, we will just create the base state required by UniformGridLayout ourselves.
            stackState = winrt::make_self<StackLayoutState>();
        }

        stackState->InitializeForContext(context, this);
    }

    void StackLayout::UninitializeForContextCore(
        Controls::VirtualizingLayoutContext const& context)
    {
        if (auto stackState = GetAsStackState(context.LayoutState()))
        {
            stackState->UninitializeForContext(context);
        }
    }

    winrt::Windows::Foundation::Size StackLayout::MeasureOverride(
        Controls::VirtualizingLayoutContext const& context,
        winrt::Windows::Foundation::Size const& availableSize)
    {
        if (!context.LayoutState())
        {
            return {};
        }

        GetAsStackState(context.LayoutState())->OnMeasureStart();

        const auto desiredSize = GetFlowAlgorithm(context).Measure(
            availableSize,
            context,
            false /* isWrapping */,
            0 /* minItemSpacing */,
            m_itemSpacing,
            MAXUINT /* maxItemsPerLine */,
            GetScrollOrientation(),
            IsVirtualizationEnabled(),
            LayoutId());
        return { desiredSize.Width, desiredSize.Height };
    }

    winrt::Windows::Foundation::Size StackLayout::ArrangeOverride(
        Controls::VirtualizingLayoutContext const& context,
        winrt::Windows::Foundation::Size const& finalSize)
    {
        if (!context.LayoutState())
        {
            return {};
        }

        const auto value = GetFlowAlgorithm(context).Arrange(
            finalSize,
            context,
            false /* isWraping */,
            FlowLayoutAlgorithm::LineAlignment::Start,
            LayoutId());

        return { value.Width, value.Height };
    }

    void StackLayout::OnItemsChangedCore(
        Controls::VirtualizingLayoutContext const& context,
        winrt::Windows::Foundation::IInspectable const& source,
        Interop::NotifyCollectionChangedEventArgs const& args)
    {
        if (auto layoutState = context.LayoutState())
        {
            if (auto stackState = GetAsStackState(layoutState))
            {
                if (args.Action() == Interop::NotifyCollectionChangedAction::Reset)
                {
                    stackState->OnElementSizesReset();
                }

                auto& flowAlgorithm = stackState->FlowAlgorithm();
                flowAlgorithm.OnItemsSourceChanged(source, args, context);
            }
        }

        // Always invalidate layout to keep the view accurate.
        InvalidateLayout();
    }

    Controls::FlowLayoutAnchorInfo StackLayout::GetAnchorForRealizationRect(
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
            const auto stackState = GetAsStackState(context.LayoutState());
            const auto lastExtent = stackState->FlowAlgorithm().LastExtent();

            const double averageElementSize = GetAverageElementSize(availableSize, context, stackState) + m_itemSpacing;
            const double realizationWindowOffsetInExtent = static_cast<double>(MajorStart(realizationRect)) - static_cast<double>(MajorStart(lastExtent));
            const double majorSize = MajorSize(lastExtent) == 0 ? std::max(0.0, averageElementSize * itemsCount - m_itemSpacing) : MajorSize(lastExtent);

            if (MajorSize(realizationRect) >= 0 &&
                // MajorSize = 0 will account for when a nested repeater is outside the realization rect but still being measured. Also,
                // note that if we are measuring this repeater, then we are already realizing an element to figure out the size, so we could
                // just keep that element alive. It also helps in XYFocus scenarios to have an element realized for XYFocus to find a candidate
                // in the navigating direction.
                realizationWindowOffsetInExtent + MajorSize(realizationRect) >= 0 && realizationWindowOffsetInExtent <= majorSize)
            {
                anchorIndex = averageElementSize > 0 ? static_cast<int>(std::clamp(
                    realizationWindowOffsetInExtent / averageElementSize, 0., double(itemsCount - 1))) : 0;
                offset = anchorIndex * averageElementSize + MajorStart(lastExtent);
            }
        }

        return { anchorIndex, offset };
    }

    winrt::Windows::Foundation::Rect StackLayout::GetExtent(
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

        // Constants

        const int itemsCount = context.ItemCount();
        const auto stackState = GetAsStackState(context.LayoutState());
        const double averageElementSize = GetAverageElementSize(availableSize, context, stackState) + m_itemSpacing;

        MinorSize(extent) = static_cast<float>(stackState->MaxArrangeBounds());
        MajorSize(extent) = std::max(0.0f, static_cast<float>(itemsCount * averageElementSize - m_itemSpacing));

        if (itemsCount > 0)
        {
            if (firstRealized)
            {
                assert(lastRealized);

                MajorStart(extent) = static_cast<float>(MajorStart(firstRealizedLayoutBounds) - firstRealizedItemIndex * averageElementSize);
                const auto remainingItems = itemsCount - lastRealizedItemIndex - 1;
                MajorSize(extent) = MajorEnd(lastRealizedLayoutBounds) - MajorStart(extent) + static_cast<float>(remainingItems * averageElementSize);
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

    void StackLayout::OnElementMeasured(
        Xaml::UIElement const& /*element*/,
        int index,
        winrt::Windows::Foundation::Size const& /*availableSize*/,
        winrt::Windows::Foundation::Size const& /*measureSize*/,
        winrt::Windows::Foundation::Size const& /*desiredSize*/,
        winrt::Windows::Foundation::Size const& provisionalArrangeSize,
        Controls::VirtualizingLayoutContext const& context)
    {
        const auto virtualContext = context.try_as<Controls::VirtualizingLayoutContext>();
        if (virtualContext)
        {
            const auto stackState = GetAsStackState(virtualContext.LayoutState());
            const auto provisionalArrangeSizeWinRt = provisionalArrangeSize;
            stackState->OnElementMeasured(
                index,
                Major(provisionalArrangeSizeWinRt),
                Minor(provisionalArrangeSizeWinRt));
        }
    }

    winrt::Windows::Foundation::Size StackLayout::Algorithm_GetMeasureSize(
        int /*index*/,
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& /*context*/)
    {
        return availableSize;
    }

    winrt::Windows::Foundation::Size StackLayout::Algorithm_GetProvisionalArrangeSize(
        int /*index*/,
        const winrt::Windows::Foundation::Size& /*measureSize*/,
        const winrt::Windows::Foundation::Size& desiredSize,
        const Controls::VirtualizingLayoutContext& /*context*/)
    {
        return desiredSize;
    }

    bool StackLayout::Algorithm_ShouldBreakLine(
        int /*index*/,
        double /*remainingSpace*/)
    {
        return true;
    }

    Controls::FlowLayoutAnchorInfo StackLayout::Algorithm_GetAnchorForRealizationRect(
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        return GetAnchorForRealizationRect(availableSize, context);
    }

    Controls::FlowLayoutAnchorInfo StackLayout::Algorithm_GetAnchorForTargetElement(
        int targetIndex,
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        double offset = NAN;
        int index = -1;
        const int itemsCount = context.ItemCount();

        if (targetIndex >= 0 && targetIndex < itemsCount)
        {
            index = targetIndex;
            const auto stackState = GetAsStackState(context.LayoutState());
            const double averageElementSize = GetAverageElementSize(availableSize, context, stackState) + m_itemSpacing;
            offset = index * averageElementSize + MajorStart(stackState->FlowAlgorithm().LastExtent());
        }

        return Controls::FlowLayoutAnchorInfo{ index, offset };
    }

    winrt::Windows::Foundation::Rect StackLayout::Algorithm_GetExtent(
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context,
        const Xaml::UIElement& firstRealized,
        int firstRealizedItemIndex,
        const winrt::Windows::Foundation::Rect& firstRealizedLayoutBounds,
        const Xaml::UIElement& lastRealized,
        int lastRealizedItemIndex,
        const winrt::Windows::Foundation::Rect& lastRealizedLayoutBounds)
    {
        return GetExtent(
            availableSize,
            context,
            firstRealized,
            firstRealizedItemIndex,
            firstRealizedLayoutBounds,
            lastRealized,
            lastRealizedItemIndex,
            lastRealizedLayoutBounds);
    }

    void StackLayout::Algorithm_OnElementMeasured(
        const Xaml::UIElement& element,
        int index,
        const winrt::Windows::Foundation::Size& availableSize,
        const winrt::Windows::Foundation::Size& measureSize,
        const winrt::Windows::Foundation::Size& desiredSize,
        const winrt::Windows::Foundation::Size& provisionalArrangeSize,
        const Controls::VirtualizingLayoutContext& context)
    {
        OnElementMeasured(
            element,
            index,
            availableSize,
            measureSize,
            desiredSize,
            provisionalArrangeSize,
            context);
    }

    void StackLayout::Algorithm_OnLayoutRoundFactorChanged(
        const Controls::VirtualizingLayoutContext& context)
    {
        if (auto stackState = GetAsStackState(context.LayoutState()))
        {
            stackState->OnElementSizesReset();
            InvalidateLayout();
        }
    }

    void StackLayout::Algorithm_SetFlowLayoutAnchorInfoDbg(int index, double offset)
    {
        SetLayoutAnchorInfoDbg(index, offset);
    }

    void StackLayout::changed(Property const& key)
    {
        DependencyObject::changed(key);

        if (&key == &OrientationDescriptor)
        {
            const auto orientation = Orientation();

            //Note: For StackLayout Vertical Orientation means we have a Vertical ScrollOrientation.
            //Horizontal Orientation means we have a Horizontal ScrollOrientation.
            const ScrollOrientation scrollOrientation = (orientation == Controls::Orientation::Horizontal) ? ScrollOrientation::Horizontal : ScrollOrientation::Vertical;
            OrientationBasedMeasures::SetScrollOrientation(scrollOrientation);

            UpdateIndexBasedLayoutOrientation(orientation);
        }
        else if (&key == &SpacingDescriptor)
        {
            m_itemSpacing = Spacing();
        }

        InvalidateLayout();
    }

    // Returns values that do not include m_itemSpacing.
    double StackLayout::GetAverageElementSize(
        const winrt::Windows::Foundation::Size& availableSize,
        const Controls::VirtualizingLayoutContext& context,
        const winrt::com_ptr<StackLayoutState>& stackState)
    {
        if (context.ItemCount() == 0)
        {
            return {};
        }

        if (stackState->TotalElementsMeasured() == 0)
        {
            const auto tmpElement = context.GetOrCreateElementAt(0, Controls::ElementRealizationOptions::ForceCreate | Controls::ElementRealizationOptions::SuppressAutoRecycle);
            stackState->FlowAlgorithm().MeasureElement(tmpElement, 0, availableSize, context);
            context.RecycleElement(tmpElement);
        }

        assert(stackState->TotalElementsMeasured() > 0);

        double averageElementSize = stackState->TotalElementSize() / stackState->TotalElementsMeasured();

        if (!stackState->AreElementsMeasuredRegular())
        {
            averageElementSize = round(averageElementSize);
        }

        return averageElementSize;
    }

    void StackLayout::UpdateIndexBasedLayoutOrientation(
        const Controls::Orientation& orientation)
    {
        SetIndexBasedLayoutOrientation(orientation == Controls::Orientation::Horizontal ?
            Controls::IndexBasedLayoutOrientation::LeftToRight : Controls::IndexBasedLayoutOrientation::TopToBottom);
    }

    Controls::Orientation StackLayout::DefaultOrientation() { return Controls::Orientation::Vertical; }

    bool StackLayout::DefaultIsVirtualizationEnabled() { return true; }

    void StackLayout::Algorithm_OnLineArranged(
            int /*startIndex*/,
            int /*countInLine*/,
            double /*lineSize*/,
            const Controls::VirtualizingLayoutContext& /*context*/) {}

    void StackLayout::Algorithm_SetRealizedRange(int first, int last)
    {
        firstRealized = first;
        lastRealized = last;
    }

    winrt::com_ptr<StackLayoutState> StackLayout::GetAsStackState(const winrt::Windows::Foundation::IInspectable& state)
    {
        if (!state) return nullptr;
        return winrt::get_self<StackLayoutState>(state.as<Controls::StackLayoutState>())->get_strong();
    }

    void StackLayout::InvalidateLayout()
    {
        Layout::InvalidateMeasure();
    }

    FlowLayoutAlgorithm& StackLayout::GetFlowAlgorithm(const Controls::VirtualizingLayoutContext& context)
    {
        return GetAsStackState(context.LayoutState())->FlowAlgorithm();
    }
}
