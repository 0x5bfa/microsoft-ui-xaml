// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/FlipView/FlipView.h"
#include "Automation.Peers.FlipViewAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct FlipViewAutomationPeer : generated::FlipViewAutomationPeerT<FlipViewAutomationPeer>
    {
        explicit FlipViewAutomationPeer(Controls::FlipView const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        collections::IVector<Peer> GetChildrenCore() override;
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const& item) override;
    };
}
