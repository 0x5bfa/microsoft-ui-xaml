// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SelectorBarItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SelectorBarItemAutomationPeer : generated::SelectorBarItemAutomationPeerT<SelectorBarItemAutomationPeer>
    {
        explicit SelectorBarItemAutomationPeer(Controls::SelectorBarItem const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        hstring GetClassNameCore() override { return L"Microsoft.UI.Xaml.Controls.SelectorBarItem"; }
        hstring GetLocalizedControlTypeCore() override;
        hstring GetNameCore() override;
    };
}
