// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewColumnHeader.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewColumnHeader : generated::TableViewColumnHeaderT<TableViewColumnHeader>
    {
        Peer OnCreateAutomationPeer() override;
        Tabular::TableViewColumn Column() { return column.get(); }
        mux::runtime::tracker_ref<Tabular::TableViewColumn> column{ tracking };
    };
}
