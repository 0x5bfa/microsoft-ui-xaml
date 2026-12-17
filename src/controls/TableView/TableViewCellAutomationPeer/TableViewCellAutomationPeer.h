// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewCellAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewCellAutomationPeer : generated::TableViewCellAutomationPeerT<TableViewCellAutomationPeer>
    {
        explicit TableViewCellAutomationPeer(Xaml::FrameworkElement const& value);
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const& kind) override;
        int32_t Row();
        int32_t Column();
        int32_t ColumnSpan();
        int32_t RowSpan();
        Provider ContainingGrid();
        com_array<Provider> GetRowHeaderItems();
        com_array<Provider> GetColumnHeaderItems();
        hstring GetLocalizedControlTypeCore() override;
        hstring GetNameCore() override;
    };
}
