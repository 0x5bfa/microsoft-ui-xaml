// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_APPBARBUTTON_1)
    hstring AppBarButtonAutomationPeer::GetNameCore()
    {
        auto item = Owner().try_as<Controls::AppBarButton>();
        if (!item) return {};
        auto name = Automation::AutomationProperties::GetName(item);
        return name.empty() ? item.Label() : name;
    }
#elif defined(WINUI_XAML_APPBARBUTTON_2)
    hstring AppBarButtonAutomationPeer::GetLocalizedControlTypeCore()
    {
        auto item = Owner();
        auto type = item ? Automation::AutomationProperties::GetLocalizedControlType(item) : hstring{};
        if (!type.empty()) return type;
        return Controls::implementation::bar_resource(L"UIA_AP_APPBAR_BUTTON", L"app bar button");
    }
#elif defined(WINUI_XAML_APPBARBUTTON_3)
    hstring AppBarButtonAutomationPeer::GetAcceleratorKeyCore()
    {
        auto item = Owner().try_as<Controls::AppBarButton>();
        return item ? accelerator(ButtonAutomationPeer::GetAcceleratorKeyCore(), item.KeyboardAcceleratorTextOverride()) : hstring{};
    }
#elif defined(WINUI_XAML_APPBARBUTTON_4)
    bool AppBarButtonAutomationPeer::IsKeyboardFocusableCore() { return command_focusable(Owner().try_as<Controls::Control>()); }
#elif defined(WINUI_XAML_APPBARBUTTON_5)
    AutomationPeer::Object AppBarButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern != Pattern::ExpandCollapse) return ButtonAutomationPeer::GetPatternCore(pattern);
        auto item = Owner().try_as<Controls::AppBarButton>();
        return item && item.Flyout() ? get_strong().as<Object>() : nullptr;
    }

    Automation::ExpandCollapseState AppBarButtonAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().try_as<Controls::AppBarButton>();
        return item && item.Flyout() && item.Flyout().IsOpen() ?
            Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

    void AppBarButtonAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        if (auto item = Owner().try_as<Controls::AppBarButton>()) get_self<Controls::implementation::AppBarButton>(item)->clicked();
    }

    void AppBarButtonAutomationPeer::Collapse()
    {
        if (auto item = Owner().try_as<Controls::AppBarButton>())
            if (auto flyout = item.Flyout()) flyout.Hide();
    }
#else
#include "Automation.Peers.AppBarButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AppBarButtonAutomationPeer::AppBarButtonAutomationPeer(Controls::AppBarButton const& value) : PeerBase(value) {}

    hstring AppBarButtonAutomationPeer::GetClassNameCore() { return L"AppBarButton"; }

    AppBarButtonAutomationPeer::Type AppBarButtonAutomationPeer::GetAutomationControlTypeCore()
    {
            auto type = FrameworkElementAutomationPeer::GetAutomationControlTypeCore();
            return type == Type::Custom ? Type::Button : type;
        }
}
#endif
