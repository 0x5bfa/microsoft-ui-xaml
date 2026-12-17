// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewGroupHeaderAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewGroupHeaderAutomationPeer : generated::TableViewGroupHeaderAutomationPeerT<TableViewGroupHeaderAutomationPeer>
    {
        explicit TableViewGroupHeaderAutomationPeer(Tabular::TableViewGroupHeader const& value);
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const& kind) override;
        int32_t Row();
        int32_t Column();
        int32_t ColumnSpan();
        int32_t RowSpan();
        Provider ContainingGrid();
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand();
        void Collapse();
        void change(bool);
        hstring GetNameCore() override;
    };
}
