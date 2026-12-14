// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewCellsPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewCellsPanel : generated::TableViewCellsPanelT<TableViewCellsPanel>
    {
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
    };
}
