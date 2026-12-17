// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewAutomationPeer : generated::TableViewAutomationPeerT<TableViewAutomationPeer>
    {
        explicit TableViewAutomationPeer(Tabular::TableView const& value);
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const& kind) override;
        bool CanSelectMultiple();
        bool IsSelectionRequired();
        com_array<Provider> GetSelection();
        int32_t RowCount();
        int32_t ColumnCount();
        Provider GetItem(int32_t row, int32_t column);
        com_array<Provider> GetRowHeaders();
        com_array<Provider> GetColumnHeaders();
        Automation::RowOrColumnMajor RowOrColumnMajor();
        Provider FindItemByProperty(Provider const&, Automation::AutomationProperty const&, Object const&);
        winrt::Windows::Foundation::Collections::IVector<Peer> GetChildrenCore() override;
    };
}
