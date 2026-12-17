// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ListBoxItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ListBoxItem::Peer ListBoxItem::OnCreateAutomationPeer()
    {
            return Automation::Peers::ListBoxItemAutomationPeer(self().as<Controls::ListBoxItem>());
        }
}
