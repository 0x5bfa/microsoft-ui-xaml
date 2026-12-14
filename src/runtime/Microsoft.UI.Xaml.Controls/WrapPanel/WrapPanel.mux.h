// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.WrapPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct WrapPanel : generated::WrapPanelT<WrapPanel>
    {
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Horizontal; }
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;

    private:
        Size update_rows(Visuals const&, Size);
        std::vector<Rect> slots;
        float measuredLength{};
    };
}
