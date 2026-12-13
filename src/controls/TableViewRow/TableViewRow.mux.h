// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewRow.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewRow : generated::TableViewRowT<TableViewRow>
    {
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override { return cells.get(); }
        void selected(bool value) { update(IsSelectedDescriptor, Source::Inherited, box_value(value)); }
        mux::runtime::tracker_ref<Tabular::TableViewCellsPanel> cells{ tracking };
        weak_ref<Tabular::TableView> table;
        int32_t index{ -1 };
    };
}
