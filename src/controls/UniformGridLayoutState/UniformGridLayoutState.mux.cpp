// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/UniformGridLayoutState/UniformGridLayoutState.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void UniformGridLayoutState::InitializeForContext(
        const Controls::VirtualizingLayoutContext& context,
        IFlowLayoutAlgorithmDelegates* callbacks)
    {
        m_flowAlgorithm.InitializeForContext(context, callbacks);
        context.LayoutState(get_strong().as<Controls::UniformGridLayoutState>());
    }

    void UniformGridLayoutState::UninitializeForContext(const Controls::VirtualizingLayoutContext& context)
    {
        m_flowAlgorithm.UninitializeForContext(context);
    }

    void UniformGridLayoutState::EnsureElementSize(
        const winrt::Windows::Foundation::Size availableSize,
        const Controls::VirtualizingLayoutContext& context,
        const double layoutItemWidth,
        const double layoutItemHeight,
        const Controls::UniformGridLayoutItemsStretch& stretch,
        const Controls::Orientation& orientation,
        const double minRowSpacing,
        const double minColumnSpacing,
        unsigned int maxItemsPerLine)
    {
        if (maxItemsPerLine == 0)
        {
            maxItemsPerLine = 1;
        }

        if (context.ItemCount() > 0)
        {
            // If the first element is realized we don't need to get it from the context.
            if (auto realizedElement = m_flowAlgorithm.GetElementIfRealized(0))
            {
                // This is relatively cheap, when item 0 is realized, always use it to find the size.
                realizedElement.Measure(CalculateAvailableSize(availableSize, orientation, stretch, maxItemsPerLine, layoutItemWidth, layoutItemHeight, minRowSpacing, minColumnSpacing));
                SetSize(realizedElement.DesiredSize(), layoutItemWidth, layoutItemHeight, availableSize, stretch, orientation, minRowSpacing, minColumnSpacing, maxItemsPerLine);
            }
            else
            {
                // Not realized by flowlayout, so do this now but just once per layout pass since this is expensive and
                // has the potential to repeatedly invalidate layout due to recycling causing layout cycles.
                if (!m_isEffectiveSizeValid)
                {
                    if (const auto firstElement = context.GetOrCreateElementAt(0, Controls::ElementRealizationOptions::ForceCreate))
                    {
                        firstElement.Measure(CalculateAvailableSize(availableSize, orientation, stretch, maxItemsPerLine, layoutItemWidth, layoutItemHeight, minRowSpacing, minColumnSpacing));
                        SetSize(firstElement.DesiredSize(), layoutItemWidth, layoutItemHeight, availableSize, stretch, orientation, minRowSpacing, minColumnSpacing, maxItemsPerLine);
                        context.RecycleElement(firstElement);
                    }
                }
            }

            m_isEffectiveSizeValid = true;
        }
    }

    void UniformGridLayoutState::InvalidateElementSize()
    {
        m_isEffectiveSizeValid = false;
    }

    winrt::Windows::Foundation::Size UniformGridLayoutState::CalculateAvailableSize(
        const winrt::Windows::Foundation::Size availableSize,
        const Controls::Orientation orientation,
        const Controls::UniformGridLayoutItemsStretch& stretch,
        const unsigned int maxItemsPerLine,
        const double itemWidth,
        const double itemHeight,
        const double minRowSpacing,
        const double minColumnSpacing) const
    {
        // Since some controls might have certain requirements when rendering (e.g. maintaining an aspect ratio),
        // we will let elements know the actual size they will get within our layout and let them measure based on that assumption.
        // That way we ensure that no gaps will be created within our layout because of a control deciding it doesn't need as much height (or width)
        // for the column width (or row height) being provided.
        if (orientation == Controls::Orientation::Horizontal)
        {
            if (!std::isnan(itemWidth) && std::isfinite(availableSize.Width))
            {
                double allowedColumnWidth = itemWidth;
                if (stretch != Controls::UniformGridLayoutItemsStretch::None)
                {
                    allowedColumnWidth += CalculateExtraPixelsInLine(maxItemsPerLine, availableSize.Width, itemWidth, minColumnSpacing);
                }
                return winrt::Windows::Foundation::Size{ static_cast<float>(allowedColumnWidth), availableSize.Height };
            }
        }
        else
        {
            if (!std::isnan(itemHeight) && std::isfinite(availableSize.Height))
            {
                double allowedRowHeight = itemHeight;
                if (stretch != Controls::UniformGridLayoutItemsStretch::None)
                {
                    allowedRowHeight += CalculateExtraPixelsInLine(maxItemsPerLine, availableSize.Height, itemHeight, minRowSpacing);
                }
                return winrt::Windows::Foundation::Size{ availableSize.Width, static_cast<float>(allowedRowHeight) };
            }
        }
        return availableSize;
    }

    double UniformGridLayoutState::CalculateExtraPixelsInLine(
        const unsigned int maxItemsPerLine,
        const float availableSizeMinor,
        const double itemSizeMinor,
        const double minorItemSpacing) const
    {
        const auto numItemsPerColumn = [](const unsigned int maxItemsPerLine, const float availableSizeMinor, const double itemSizeMinor, const double minorItemSpacing)
        {
            const unsigned int numItemsBasedOnSize = static_cast<unsigned int>(std::max(1.0, availableSizeMinor / (itemSizeMinor + minorItemSpacing)));
            if (numItemsBasedOnSize == 0)
            {
                return maxItemsPerLine;
            }
            else
            {
                return std::min(maxItemsPerLine, numItemsBasedOnSize);
            }
        }(maxItemsPerLine,availableSizeMinor,itemSizeMinor,minorItemSpacing);

        const auto usedSpace = (numItemsPerColumn * (itemSizeMinor + minorItemSpacing)) - minorItemSpacing;
        const auto remainingSpace = static_cast<int>(availableSizeMinor - usedSpace);
        return remainingSpace / static_cast<int>(numItemsPerColumn);
    }

    void UniformGridLayoutState::SetSize(
        const winrt::Windows::Foundation::Size& desiredItemSize,
        const double layoutItemWidth,
        const double layoutItemHeight,
        const winrt::Windows::Foundation::Size availableSize,
        const Controls::UniformGridLayoutItemsStretch& stretch,
        const Controls::Orientation& orientation,
        const double minRowSpacing,
        const double minColumnSpacing,
        unsigned int maxItemsPerLine)
    {
        if (maxItemsPerLine == 0)
        {
            maxItemsPerLine = 1;
        }

        m_effectiveItemWidth = (std::isnan(layoutItemWidth) ? desiredItemSize.Width : layoutItemWidth);
        m_effectiveItemHeight = (std::isnan(layoutItemHeight) ? desiredItemSize.Height : layoutItemHeight);

        const auto availableSizeMinor = orientation == Controls::Orientation::Horizontal ? availableSize.Width : availableSize.Height;
        const auto minorItemSpacing = orientation == Controls::Orientation::Vertical ? minRowSpacing : minColumnSpacing;
        const auto itemSizeMinor = orientation == Controls::Orientation::Horizontal ? m_effectiveItemWidth : m_effectiveItemHeight;

        double extraMinorPixelsForEachItem = 0.0;
        if (std::isfinite(availableSizeMinor))
        {
            extraMinorPixelsForEachItem = CalculateExtraPixelsInLine(maxItemsPerLine, availableSizeMinor, itemSizeMinor, minorItemSpacing);
        }

        if (stretch == Controls::UniformGridLayoutItemsStretch::Fill)
        {
            if (orientation == Controls::Orientation::Horizontal)
            {
                m_effectiveItemWidth += extraMinorPixelsForEachItem;
            }
            else
            {
                m_effectiveItemHeight += extraMinorPixelsForEachItem;
            }
        }
        else if (stretch == Controls::UniformGridLayoutItemsStretch::Uniform)
        {
            const auto itemSizeMajor = orientation == Controls::Orientation::Horizontal ? m_effectiveItemHeight : m_effectiveItemWidth;
            const auto extraMajorPixelsForEachItem = itemSizeMajor * (extraMinorPixelsForEachItem / itemSizeMinor);

            if (orientation == Controls::Orientation::Horizontal)
            {
                m_effectiveItemWidth += extraMinorPixelsForEachItem;
                m_effectiveItemHeight += extraMajorPixelsForEachItem;
            }
            else
            {
                m_effectiveItemHeight += extraMinorPixelsForEachItem;
                m_effectiveItemWidth += extraMajorPixelsForEachItem;
            }
        }
    }
}
