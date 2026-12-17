// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEPEERS)
    TableViewRow::Peer TableViewRow::OnCreateAutomationPeer()
    {
        return Tabular::TableViewRowAutomationPeer(self().as<Tabular::TableViewRow>());
    }
#else
#include "Controls.Tabular.TableViewRow.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    Visual TableViewRow::default_content() { return cells.get(); }

    void TableViewRow::selected(bool value) { update(IsSelectedDescriptor, Source::Inherited, box_value(value)); }
}
#endif
