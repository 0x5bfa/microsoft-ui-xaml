// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.GridViewHeaderItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    GridViewHeaderItem::Peer GridViewHeaderItem::OnCreateAutomationPeer()
    {
            return Automation::Peers::GridViewHeaderItemAutomationPeer(self().as<Controls::GridViewHeaderItem>());
        }
}
