// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/FlowLayout/FlowLayoutAlgorithm.h"
#include "Controls.UniformGridLayoutState.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct UniformGridLayoutState : mux::runtime::Tracked<UniformGridLayoutState,
        UniformGridLayoutStateT<UniformGridLayoutState, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    public:
        void InitializeForContext(
            const Controls::VirtualizingLayoutContext& context,
            IFlowLayoutAlgorithmDelegates* callbacks);
        void UninitializeForContext(const Controls::VirtualizingLayoutContext& context);

        FlowLayoutAlgorithm& FlowAlgorithm() { return m_flowAlgorithm; }
        double EffectiveItemWidth() const { return m_effectiveItemWidth; }
        double EffectiveItemHeight() const { return m_effectiveItemHeight; }

        void EnsureElementSize(
            const winrt::Windows::Foundation::Size availableSize,
            const Controls::VirtualizingLayoutContext& context,
            const double itemWidth,
            const double itemHeight,
            const Controls::UniformGridLayoutItemsStretch& stretch,
            const Controls::Orientation& orientation,
            const double minRowSpacing,
            const double minColumnSpacing,
            unsigned int maxItemsPerLine);
        void InvalidateElementSize();

    private:
        FlowLayoutAlgorithm m_flowAlgorithm{ tracking };
        bool m_isEffectiveSizeValid{ false };
        double m_effectiveItemWidth{ 0.0 };
        double m_effectiveItemHeight{ 0.0 };

        winrt::Windows::Foundation::Size CalculateAvailableSize(
            const winrt::Windows::Foundation::Size availableSize,
            const Controls::Orientation orientation,
            const Controls::UniformGridLayoutItemsStretch& stretch,
            const unsigned int maxItemsPerLine,
            const double itemWidth,
            const double itemHeight,
            const double minRowSpacing,
            const double minColumnSpacing) const;

        double CalculateExtraPixelsInLine(
            const unsigned int maxItemsPerLine,
            const float availableSizeMinor,
            const double itemSizeMinor,
            const double minorItemSpacing) const;

        void SetSize(const winrt::Windows::Foundation::Size& desiredItemSize,
            const double itemWidth,
            const double itemHeight,
            const winrt::Windows::Foundation::Size availableSize,
            const Controls::UniformGridLayoutItemsStretch& stretch,
            const Controls::Orientation& orientation,
            const double minRowSpacing,
            const double minColumnSpacing,
            unsigned int maxItemsPerLine);
    };
}
