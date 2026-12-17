// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/StackLayout/StackLayoutState.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void StackLayoutState::InitializeForContext(
        const Controls::VirtualizingLayoutContext& context,
        IFlowLayoutAlgorithmDelegates* callbacks)
    {
        m_flowAlgorithm.InitializeForContext(context, callbacks);
        if (m_estimationBuffer.size() == 0)
        {
            m_estimationBuffer.resize(BufferSize, c_unmeasuredSize);
        }

        context.LayoutState(get_strong().as<Controls::StackLayoutState>());
    }

    void StackLayoutState::UninitializeForContext(const Controls::VirtualizingLayoutContext& context)
    {
        m_flowAlgorithm.UninitializeForContext(context);
    }

    void StackLayoutState::OnElementMeasured(int elementIndex, double majorSize, double minorSize)
    {
        const int estimationBufferIndex = elementIndex % m_estimationBuffer.size();
        const double bufferedSize = m_estimationBuffer[estimationBufferIndex];
        const bool alreadyMeasured = bufferedSize != c_unmeasuredSize;
        const double lastElementSize = m_lastElementSize;

        if (!alreadyMeasured)
        {
            m_totalElementsMeasured++;
        }

        m_totalElementSize -= alreadyMeasured ? bufferedSize : 0.0;
        m_totalElementSize += majorSize;
        m_lastElementSize = majorSize;
        m_estimationBuffer[estimationBufferIndex] = majorSize;

        if (m_areElementsMeasuredRegular && lastElementSize != 0.0 && lastElementSize != m_lastElementSize)
        {
            // Elements in the StackLayout are declared irregular as two elements have different desired major sizes.
            m_areElementsMeasuredRegular = false;
        }

        m_maxArrangeBounds = std::max(m_maxArrangeBounds, minorSize);
    }

    void StackLayoutState::OnMeasureStart()
    {
        m_maxArrangeBounds = 0.0;
    }

    // Invoked when the StackLayout's source is reset with a NotifyCollectionChangedAction::Reset.
    void StackLayoutState::OnElementSizesReset()
    {
        // Assume the new elements are regular again.
        m_areElementsMeasuredRegular = true;
        m_totalElementsMeasured = 0;
        m_totalElementSize = 0.0;
        m_lastElementSize = 0.0;
        m_estimationBuffer.clear();
        m_estimationBuffer.resize(BufferSize, c_unmeasuredSize);
    }

    FlowLayoutAlgorithm& StackLayoutState::FlowAlgorithm() { return m_flowAlgorithm; }

    double StackLayoutState::TotalElementSize() const { return m_totalElementSize; }

    double StackLayoutState::MaxArrangeBounds() const { return m_maxArrangeBounds; }

    bool StackLayoutState::AreElementsMeasuredRegular() const { return m_areElementsMeasuredRegular; }

    int StackLayoutState::TotalElementsMeasured() const { return m_totalElementsMeasured; }
}
