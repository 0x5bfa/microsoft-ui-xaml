// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ResizeGripperAutomationPeer.mux.g.h"
#include "runtime/Microsoft.UI.Xaml/Resources/TabularStrings.h"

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
            auto name = mux::runtime::tabular_string(L"ResizeGripperName", L"Resize gripper");
            auto gripper = Owner().try_as<Controls::ResizeGripper>();
            return gripper ? mux::runtime::tabular_pair(L"ResizeGripperNameFormat", L"%1!s!, %2!s!", gripper.OwnerName(), name) : name;
        }
    };
}
