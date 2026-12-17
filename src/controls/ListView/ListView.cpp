// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ListView.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ListView::Peer ListView::OnCreateAutomationPeer()
    {
            return Automation::Peers::ListViewAutomationPeer(self().as<Controls::ListView>());
        }

    bool ListView::IsItemItsOwnContainerOverride(Object const& item) { return !!item.try_as<Controls::ListViewItem>(); }

    ListView::Container ListView::GetContainerForItemOverride() { return Controls::ListViewItem{}; }
}
