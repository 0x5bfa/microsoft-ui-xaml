// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_APPBARBUTTON_1)
    hstring AppBarToggleButtonAutomationPeer::GetNameCore()
    {
        auto item = Owner().try_as<Controls::AppBarToggleButton>();
        if (!item) return {};
        auto name = Automation::AutomationProperties::GetName(item);
        return name.empty() ? item.Label() : name;
    }
#elif defined(WINUI_XAML_APPBARBUTTON_2)
    hstring AppBarToggleButtonAutomationPeer::GetLocalizedControlTypeCore()
    {
        auto item = Owner();
        auto type = item ? Automation::AutomationProperties::GetLocalizedControlType(item) : hstring{};
        if (!type.empty()) return type;
        return Controls::implementation::bar_resource(L"UIA_AP_APPBAR_TOGGLEBUTTON", L"app bar toggle button");
    }
#elif defined(WINUI_XAML_APPBARBUTTON_3)
    hstring AppBarToggleButtonAutomationPeer::GetAcceleratorKeyCore()
    {
        auto item = Owner().try_as<Controls::AppBarToggleButton>();
        return item ? accelerator(ToggleButtonAutomationPeer::GetAcceleratorKeyCore(), item.KeyboardAcceleratorTextOverride()) : hstring{};
    }
#elif defined(WINUI_XAML_APPBARBUTTON_4)
    bool AppBarToggleButtonAutomationPeer::IsKeyboardFocusableCore() { return command_focusable(Owner().try_as<Controls::Control>()); }
#else
#include "Automation.Peers.AppBarToggleButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AppBarToggleButtonAutomationPeer::AppBarToggleButtonAutomationPeer(Controls::AppBarToggleButton const& value) : PeerBase(value) {}

    hstring AppBarToggleButtonAutomationPeer::GetClassNameCore() { return L"AppBarToggleButton"; }

    AppBarToggleButtonAutomationPeer::Type AppBarToggleButtonAutomationPeer::GetAutomationControlTypeCore()
    {
            auto type = FrameworkElementAutomationPeer::GetAutomationControlTypeCore();
            return type == Type::Custom ? Type::Button : type;
        }
}
#endif
