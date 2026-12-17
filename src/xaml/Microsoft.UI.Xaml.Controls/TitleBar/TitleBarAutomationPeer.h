// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TitleBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TitleBarAutomationPeer : generated::TitleBarAutomationPeerT<TitleBarAutomationPeer>
    {
        explicit TitleBarAutomationPeer(Controls::TitleBar const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::TitleBar; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::TitleBar>()); }
        hstring GetNameCore() override
        {
            if (auto name = AutomationPeer::GetNameCore(); !name.empty()) return name;
            if (auto bar = Owner().try_as<Controls::TitleBar>()) return bar.Title();
            return {};
        }
    };
}
