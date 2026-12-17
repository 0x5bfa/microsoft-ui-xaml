// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SelectorBarItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SelectorBarItemAutomationPeer : generated::SelectorBarItemAutomationPeerT<SelectorBarItemAutomationPeer>
    {
        explicit SelectorBarItemAutomationPeer(Controls::SelectorBarItem const& value);
        hstring GetClassNameCore() override;
        hstring GetLocalizedControlTypeCore() override;
        hstring GetNameCore() override;
    };
}
