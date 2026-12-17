// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.BreadcrumbBarItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct BreadcrumbBarItemAutomationPeer : generated::BreadcrumbBarItemAutomationPeerT<BreadcrumbBarItemAutomationPeer>
    {
        explicit BreadcrumbBarItemAutomationPeer(Controls::BreadcrumbBarItem const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetLocalizedControlTypeCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        void Invoke();
    };
}
