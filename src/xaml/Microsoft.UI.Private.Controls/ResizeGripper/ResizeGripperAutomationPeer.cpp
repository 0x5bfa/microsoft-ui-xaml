// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Microsoft.UI.Private.Controls.ResizeGripperAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    ResizeGripperAutomationPeer::ResizeGripperAutomationPeer(Controls::ResizeGripper const& element) { owner = element; }

    Type ResizeGripperAutomationPeer::GetAutomationControlTypeCore() { return Type::Thumb; }

    hstring ResizeGripperAutomationPeer::GetClassNameCore() { return L"ResizeGripper"; }

    hstring ResizeGripperAutomationPeer::GetNameCore()
    {
            if (auto name = AutomationPeer::GetNameCore(); !name.empty()) return name;
            auto name = mux::runtime::tabular_string(L"ResizeGripperName", L"Resize gripper");
            auto gripper = Owner().try_as<Controls::ResizeGripper>();
            return gripper ? mux::runtime::tabular_pair(L"ResizeGripperNameFormat", L"%1!s!, %2!s!", gripper.OwnerName(), name) : name;
        }
}
