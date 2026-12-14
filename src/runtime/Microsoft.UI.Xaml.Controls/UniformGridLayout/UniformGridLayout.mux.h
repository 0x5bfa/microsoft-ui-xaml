// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/UniformGridLayoutState/UniformGridLayoutState.mux.h"
#include "Controls.UniformGridLayout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct UniformGridLayout : generated::UniformGridLayoutT<UniformGridLayout>, IFlowLayoutAlgorithmDelegates, OrientationBasedMeasures
    {
        UniformGridLayout();
        static auto DefaultOrientation() { return Controls::Orientation::Horizontal; }
        static int32_t DefaultMaximumRowsOrColumns() { return -1; }

        void InitializeForContextCore(Controls::VirtualizingLayoutContext const& context) override;
        void UninitializeForContextCore(Controls::VirtualizingLayoutContext const& context) override;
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
            const Xaml::UIElement& /*element*/,
            int /*index*/,
            const winrt::Windows::Foundation::Size& /*availableSize*/,
            const winrt::Windows::Foundation::Size& /*measureSize*/,
            const winrt::Windows::Foundation::Size& /*desiredSize*/,
            const winrt::Windows::Foundation::Size& /*provisionalArrangeSize*/,
            const Controls::VirtualizingLayoutContext& /*context*/) override {}
        void Algorithm_OnLineArranged(
            int /*startIndex*/,
            int /*countInLine*/,
            double /*lineSize*/,
            const Controls::VirtualizingLayoutContext& /*context*/) override {}
        void Algorithm_OnLayoutRoundFactorChanged(
            const Controls::VirtualizingLayoutContext& /*context*/) override {}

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
        // Methods
        unsigned int GetItemsPerLine(
            winrt::Windows::Foundation::Size const& availableSize,
            Controls::VirtualizingLayoutContext const& context);
        float GetMinorItemSizeWithSpacing(
            Controls::VirtualizingLayoutContext const& context);
        float GetMajorItemSizeWithSpacing(
            Controls::VirtualizingLayoutContext const& context);
        float GetMajorSize(
            int itemsCount,
            unsigned int itemsPerLine,
            float majorItemSizeWithSpacing);

        winrt::Windows::Foundation::Rect GetLayoutRectForDataIndex(
            const winrt::Windows::Foundation::Size& availableSize,
            int index,
            const winrt::Windows::Foundation::Rect& lastExtent,
            const Controls::VirtualizingLayoutContext& context);

        winrt::com_ptr<UniformGridLayoutState> GetAsGridState(
            const winrt::Windows::Foundation::IInspectable& state)
        {
            if (!state) return nullptr;
            return winrt::get_self<UniformGridLayoutState>(state.as<Controls::UniformGridLayoutState>())->get_strong();
        }

        FlowLayoutAlgorithm& GetFlowAlgorithm(
            const Controls::VirtualizingLayoutContext& context)
        {
            return GetAsGridState(context.LayoutState())->FlowAlgorithm();
        }

        void InvalidateLayout()
        {
            Layout::InvalidateMeasure();
        }

        double LineSpacing()
        {
            return Orientation() == Controls::Orientation::Horizontal ? m_minRowSpacing: m_minColumnSpacing;
        }

        double MinItemSpacing()
        {
            return Orientation() == Controls::Orientation::Horizontal ? m_minColumnSpacing: m_minRowSpacing;
        }

        void UpdateIndexBasedLayoutOrientation(const Controls::Orientation& orientation);

        // Fields
        double m_minItemWidth{NAN};
        double m_minItemHeight{NAN};
        double m_minRowSpacing{};
        double m_minColumnSpacing{};
        Controls::UniformGridLayoutItemsJustification m_itemsJustification{ Controls::UniformGridLayoutItemsJustification::Start };
        Controls::UniformGridLayoutItemsStretch m_itemsStretch{ Controls::UniformGridLayoutItemsStretch::None };
        unsigned int m_maximumRowsOrColumns{MAXUINT};
        // !!! WARNING !!!
        // Any storage here needs to be related to layout configuration.
        // layout specific state needs to be stored in UniformGridLayoutState.
     };
}
