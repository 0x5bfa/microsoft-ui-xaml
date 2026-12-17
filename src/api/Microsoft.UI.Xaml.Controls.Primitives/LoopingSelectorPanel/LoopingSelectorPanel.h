// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.LoopingSelectorPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct LoopingSelectorPanel : generated::LoopingSelectorPanelT<LoopingSelectorPanel>
    {
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        bool AreHorizontalSnapPointsRegular() { return true; }
        bool AreVerticalSnapPointsRegular() { return true; }
        winrt::Windows::Foundation::Collections::IVectorView<float> GetIrregularSnapPoints(
            Controls::Orientation, Primitives::SnapPointsAlignment) { throw hresult_error(E_FAIL); }
        float GetRegularSnapPoints(Controls::Orientation, Primitives::SnapPointsAlignment, float& offset)
        {
            offset = interval * 0.5f;
            return interval;
        }
        float interval{};
    };
}
