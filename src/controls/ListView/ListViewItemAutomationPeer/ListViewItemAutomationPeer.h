// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListViewItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListViewItemAutomationPeer : generated::ListViewItemAutomationPeerT<ListViewItemAutomationPeer>
    {
        explicit ListViewItemAutomationPeer(Controls::ListViewItem const& value);
        hstring GetClassNameCore() override;
        Object GetPatternCore(Pattern const&) override;
        Type GetAutomationControlTypeCore() override;
    };
}
