// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.MenuFlyoutItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct MenuFlyoutItemAutomationPeer : generated::MenuFlyoutItemAutomationPeerT<MenuFlyoutItemAutomationPeer>
    {
        explicit MenuFlyoutItemAutomationPeer(Controls::MenuFlyoutItem const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::MenuItem; }
        hstring GetNameCore() override;
        hstring GetAcceleratorKeyCore() override;
        int32_t GetPositionInSetCore() override;
        int32_t GetSizeOfSetCore() override;
        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::Invoke ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        void Invoke();
    };
}
