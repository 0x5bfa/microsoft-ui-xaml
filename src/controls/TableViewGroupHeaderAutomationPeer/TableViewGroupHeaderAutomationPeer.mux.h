// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewGroupHeaderAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewGroupHeaderAutomationPeer : generated::TableViewGroupHeaderAutomationPeerT<TableViewGroupHeaderAutomationPeer>
    {
        explicit TableViewGroupHeaderAutomationPeer(Tabular::TableViewGroupHeader const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Group; }
        Object GetPatternCore(Pattern const& kind) override
        {
            if (kind == Pattern::GridItem) return get_strong().as<Automation::Provider::IGridItemProvider>();
            if (kind == Pattern::ExpandCollapse) return get_strong().as<Automation::Provider::IExpandCollapseProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }
        int32_t Row();
        int32_t Column() { return 0; }
        int32_t ColumnSpan();
        int32_t RowSpan() { return 1; }
        Provider ContainingGrid();
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand() { change(true); }
        void Collapse() { change(false); }
        void change(bool);
        hstring GetNameCore() override;
    };
}
