// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ToggleMenuFlyoutItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ToggleMenuFlyoutItemAutomationPeer : generated::ToggleMenuFlyoutItemAutomationPeerT<ToggleMenuFlyoutItemAutomationPeer>
    {
        explicit ToggleMenuFlyoutItemAutomationPeer(Controls::ToggleMenuFlyoutItem const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::MenuItem; }
        hstring GetNameCore() override;
        hstring GetAcceleratorKeyCore() override;
        int32_t GetPositionInSetCore() override;
        int32_t GetSizeOfSetCore() override;
        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::Toggle ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        Automation::ToggleState ToggleState();
        void Toggle();
    };
}
