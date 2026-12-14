// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/FlowLayout/FlowLayoutAlgorithm.h"
#include "Controls.StackLayoutState.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct StackLayoutState : mux::runtime::Tracked<StackLayoutState,
        StackLayoutStateT<StackLayoutState, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    public:
        void InitializeForContext(
            const Controls::VirtualizingLayoutContext& context,
            IFlowLayoutAlgorithmDelegates* callbacks);
        void UninitializeForContext(const Controls::VirtualizingLayoutContext& context);
        void OnElementMeasured(int elementIndex, double majorSize, double minorSize);
        void OnMeasureStart();
        void OnElementSizesReset();

        FlowLayoutAlgorithm& FlowAlgorithm() { return m_flowAlgorithm; }
        double TotalElementSize() const { return m_totalElementSize; }
        double MaxArrangeBounds() const { return m_maxArrangeBounds; }
        bool AreElementsMeasuredRegular() const { return m_areElementsMeasuredRegular; }
        int TotalElementsMeasured() const { return m_totalElementsMeasured; }

    private:
        FlowLayoutAlgorithm m_flowAlgorithm{ tracking };
        std::vector<double> m_estimationBuffer{};
        double m_lastElementSize{};
        double m_totalElementSize{};
        // During the measure pass, as we measure the elements, we will keep track
        // of the largest arrange bounds in the non-virtualizing direction. This value
        // is going to be used in the calculation of the extent.
        double m_maxArrangeBounds{};
        bool m_areElementsMeasuredRegular{ true };
        int m_totalElementsMeasured{};

        static const int BufferSize = 100;

        // Sentinel for slots that have not been measured yet. It cannot be 0.0, which is a size a collapsed element
        // legitimately reports: such a slot would then be counted as a new measurement on every re-measure, inflating
        // m_totalElementsMeasured while adding nothing to m_totalElementSize and decaying the average element size.
        static constexpr double c_unmeasuredSize = -1.0;
    };
}
