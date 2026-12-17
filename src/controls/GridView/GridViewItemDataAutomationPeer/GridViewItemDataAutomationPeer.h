// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.GridViewItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct GridViewItemDataAutomationPeer : generated::GridViewItemDataAutomationPeerT<GridViewItemDataAutomationPeer>
    {
        GridViewItemDataAutomationPeer(Object const& item, Peers::GridViewAutomationPeer const& parent);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const&) override;
        void ScrollIntoView();
        void Realize() override;
    };
}
