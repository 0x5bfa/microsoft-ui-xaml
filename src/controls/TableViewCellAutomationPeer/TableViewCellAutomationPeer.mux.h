// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewCellAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewCellAutomationPeer : generated::TableViewCellAutomationPeerT<TableViewCellAutomationPeer>
    {
        explicit TableViewCellAutomationPeer(Xaml::FrameworkElement const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::DataItem; }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::GridItem) return get_strong().as<Automation::Provider::IGridItemProvider>();
            if (kind == Pattern::TableItem) return get_strong().as<Automation::Provider::ITableItemProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
        int32_t Row();
        int32_t Column();
        int32_t ColumnSpan() { return 1; }
        int32_t RowSpan() { return 1; }
        Provider ContainingGrid();
        com_array<Provider> GetRowHeaderItems() { return {}; }
        com_array<Provider> GetColumnHeaderItems();
        hstring GetLocalizedControlTypeCore() override;
        hstring GetNameCore() override;
    };
}
