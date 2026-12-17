// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TitleBarAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TitleBarAutomationPeer::TitleBarAutomationPeer(Controls::TitleBar const& value) { owner = value; }

    TitleBarAutomationPeer::Type TitleBarAutomationPeer::GetAutomationControlTypeCore() { return Type::TitleBar; }

    hstring TitleBarAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::TitleBar>()); }

    hstring TitleBarAutomationPeer::GetNameCore()
    {
            if (auto name = AutomationPeer::GetNameCore(); !name.empty()) return name;
            if (auto bar = Owner().try_as<Controls::TitleBar>()) return bar.Title();
            return {};
        }
}
