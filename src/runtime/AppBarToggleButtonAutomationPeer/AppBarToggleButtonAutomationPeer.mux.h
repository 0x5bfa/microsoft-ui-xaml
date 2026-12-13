// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AppBarToggleButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AppBarToggleButtonAutomationPeer : AppBarToggleButtonAutomationPeerT<AppBarToggleButtonAutomationPeer, ToggleButtonAutomationPeer>
    {
        using PeerBase = AppBarToggleButtonAutomationPeerT<AppBarToggleButtonAutomationPeer, ToggleButtonAutomationPeer>;
        explicit AppBarToggleButtonAutomationPeer(Controls::AppBarToggleButton const& value) : PeerBase(value) {}
        hstring GetClassNameCore() override { return L"AppBarToggleButton"; }
        Type GetAutomationControlTypeCore() override
        {
            auto type = FrameworkElementAutomationPeer::GetAutomationControlTypeCore();
            return type == Type::Custom ? Type::Button : type;
        }
        hstring GetNameCore() override;
        hstring GetLocalizedControlTypeCore() override;
        hstring GetAcceleratorKeyCore() override;
        bool IsKeyboardFocusableCore() override;
    };
}
