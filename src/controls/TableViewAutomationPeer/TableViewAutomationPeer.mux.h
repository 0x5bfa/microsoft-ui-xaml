// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewAutomationPeer : generated::TableViewAutomationPeerT<TableViewAutomationPeer>
    {
        explicit TableViewAutomationPeer(Tabular::TableView const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::DataGrid; }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::Grid) return get_strong().as<Automation::Provider::IGridProvider>();
            if (kind == Pattern::Table) return get_strong().as<Automation::Provider::ITableProvider>();
            if (kind == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            if (kind == Pattern::ItemContainer) return get_strong().as<Automation::Provider::IItemContainerProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
        bool CanSelectMultiple() { return false; }
        bool IsSelectionRequired() { return false; }
        com_array<Provider> GetSelection();
        int32_t RowCount();
        int32_t ColumnCount();
        Provider GetItem(int32_t row, int32_t column);
        com_array<Provider> GetRowHeaders() { return {}; }
        com_array<Provider> GetColumnHeaders();
        Automation::RowOrColumnMajor RowOrColumnMajor() { return Automation::RowOrColumnMajor::RowMajor; }
        Provider FindItemByProperty(Provider const&, Automation::AutomationProperty const&, Object const&);
        winrt::Windows::Foundation::Collections::IVector<Peer> GetChildrenCore() override;
    };
}
