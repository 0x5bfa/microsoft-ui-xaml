// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.CalendarPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct CalendarPanel : generated::CalendarPanelT<CalendarPanel>
    {
        void dimensions(int columns, int rows, int offset = 0, float minHeight = 40, int startRow = 0, int totalRows = 0);

        Size MeasureOverride(Size const& available) override;

        Size ArrangeOverride(Size const& finalSize) override;

        int width{ 7 }, height{ 1 }, first{};

    private:
        int realizedRow{}, extent{};
        float minimum{ 40 };
        int row_count(size_t count) const;
    };
}
