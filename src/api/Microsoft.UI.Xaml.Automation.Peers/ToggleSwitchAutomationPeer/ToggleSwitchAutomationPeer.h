// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ToggleSwitchAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ToggleSwitchAutomationPeer : generated::ToggleSwitchAutomationPeerT<ToggleSwitchAutomationPeer>
    {
        explicit ToggleSwitchAutomationPeer(Controls::ToggleSwitch const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Button; }
        hstring GetClassNameCore() override { return L"ToggleSwitch"; }
        hstring GetLocalizedControlTypeCore() override;
        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::Toggle ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        Point GetClickablePointCore() override;
        hstring GetNameCore() override;
        Automation::ToggleState ToggleState();
        void Toggle();
    };
}
