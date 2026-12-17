// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/FlowLayout/FlowLayoutState.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void FlowLayoutState::InitializeForContext(
        const Controls::VirtualizingLayoutContext& context,
        IFlowLayoutAlgorithmDelegates* callbacks)
    {
        m_flowAlgorithm.InitializeForContext(context, callbacks);

        if (m_lineSizeEstimationBuffer.size() == 0)
        {
            m_lineSizeEstimationBuffer.resize(BufferSize, c_unmeasuredLineSize);
            m_itemsPerLineEstimationBuffer.resize(BufferSize, 0.0f);
        }

        context.LayoutState(get_strong().as<Controls::FlowLayoutState>());
    }

    void FlowLayoutState::UninitializeForContext(const Controls::VirtualizingLayoutContext& context)
    {
        m_flowAlgorithm.UninitializeForContext(context);
    }

    void FlowLayoutState::OnLineArranged(int startIndex, int countInLine, double lineSize, const Controls::VirtualizingLayoutContext& context)
    {
        // If we do not have any estimation information, use the line for estimation.
        // If we do have some estimation information, don't account for the last line which is quite likely
        // different from the rest of the lines and can throw off estimation.
        if (m_totalLinesMeasured == 0 || startIndex + countInLine != context.ItemCount())
        {
            const int estimationBufferIndex = startIndex % m_lineSizeEstimationBuffer.size();
            const double bufferedLineSize = m_lineSizeEstimationBuffer[estimationBufferIndex];
            const bool alreadyMeasured = bufferedLineSize != c_unmeasuredLineSize;

            if (!alreadyMeasured)
            {
                ++m_totalLinesMeasured;
            }

            m_totalLineSize -= alreadyMeasured ? bufferedLineSize : 0.0;
            m_totalLineSize += lineSize;
            m_lineSizeEstimationBuffer[estimationBufferIndex] = lineSize;

            m_totalItemsPerLine -= m_itemsPerLineEstimationBuffer[estimationBufferIndex];
            m_totalItemsPerLine += countInLine;
            m_itemsPerLineEstimationBuffer[estimationBufferIndex] = countInLine;
        }
    }

    FlowLayoutAlgorithm& FlowLayoutState::FlowAlgorithm() { return m_flowAlgorithm; }

    double FlowLayoutState::TotalLineSize() const { return m_totalLineSize; }

    int FlowLayoutState::TotalLinesMeasured() const { return m_totalLinesMeasured; }

    double FlowLayoutState::TotalItemsPerLine() const { return m_totalItemsPerLine; }

    winrt::Windows::Foundation::Size FlowLayoutState::SpecialElementDesiredSize() const { return m_specialElementDesiredSize; }

    void FlowLayoutState::SpecialElementDesiredSize(winrt::Windows::Foundation::Size value) { m_specialElementDesiredSize = value; }
}
