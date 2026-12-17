// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ListViewHeaderItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ListViewHeaderItem::Peer ListViewHeaderItem::OnCreateAutomationPeer()
    {
            return Automation::Peers::ListViewHeaderItemAutomationPeer(self().as<Controls::ListViewHeaderItem>());
        }
}
