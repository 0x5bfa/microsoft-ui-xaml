// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ResizeGripperAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct ResizeGripperAutomationPeer : generated::ResizeGripperAutomationPeerT<ResizeGripperAutomationPeer>
    {
        explicit ResizeGripperAutomationPeer(Controls::ResizeGripper const& element) { owner = element; }
        Type GetAutomationControlTypeCore() override { return Type::Thumb; }
        hstring GetClassNameCore() override { return L"ResizeGripper"; }
        hstring GetNameCore() override
        {
            if (auto name = AutomationPeer::GetNameCore(); !name.empty()) return name;
            return Owner().as<Controls::ResizeGripper>().OwnerName();
        }
    };
}
