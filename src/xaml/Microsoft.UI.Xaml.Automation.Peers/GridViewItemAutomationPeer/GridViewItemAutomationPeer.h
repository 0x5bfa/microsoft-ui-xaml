// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.GridViewItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct GridViewItemAutomationPeer : generated::GridViewItemAutomationPeerT<GridViewItemAutomationPeer>
    {
        explicit GridViewItemAutomationPeer(Controls::GridViewItem const& value);
        hstring GetClassNameCore() override;
        Object GetPatternCore(Pattern const&) override;
        Type GetAutomationControlTypeCore() override;
    };
}
