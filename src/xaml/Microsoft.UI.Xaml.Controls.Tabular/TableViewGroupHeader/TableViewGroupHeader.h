// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Tabular.TableViewGroupHeader.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    struct TableViewGroupHeader : generated::TableViewGroupHeaderT<TableViewGroupHeader>
    {
        Peer OnCreateAutomationPeer() override;
        void expanded(bool enabled, bool value)
        {
            update(IsExpandableDescriptor, Source::Inherited, box_value(enabled));
            update(IsExpandedDescriptor, Source::Inherited, box_value(value));
        }
    };
}
