// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEPEERS)
    TableViewGroupHeader::Peer TableViewGroupHeader::OnCreateAutomationPeer()
    {
        return Tabular::TableViewGroupHeaderAutomationPeer(self().as<Tabular::TableViewGroupHeader>());
    }
#else
#include "Controls.Tabular.TableViewGroupHeader.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    void TableViewGroupHeader::expanded(bool enabled, bool value)
    {
            update(IsExpandableDescriptor, Source::Inherited, box_value(enabled));
            update(IsExpandedDescriptor, Source::Inherited, box_value(value));
        }
}
#endif
