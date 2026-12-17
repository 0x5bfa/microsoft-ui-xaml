// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_MENUFLYOUTPEERS)
    hstring MenuFlyoutItemAutomationPeer::GetNameCore() { return item_name(Owner(), FrameworkElementAutomationPeer::GetNameCore()); }
    hstring MenuFlyoutItemAutomationPeer::GetAcceleratorKeyCore()
    {
        return accelerator(Owner(), FrameworkElementAutomationPeer::GetAcceleratorKeyCore());
    }

    int32_t MenuFlyoutItemAutomationPeer::GetPositionInSetCore() { return menu_index(Owner(), true); }
    int32_t MenuFlyoutItemAutomationPeer::GetSizeOfSetCore() { return menu_index(Owner(), false); }

    void MenuFlyoutItemAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }
#else
#include "Automation.Peers.MenuFlyoutItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    MenuFlyoutItemAutomationPeer::MenuFlyoutItemAutomationPeer(Controls::MenuFlyoutItem const& value) { owner = value; }

    MenuFlyoutItemAutomationPeer::Type MenuFlyoutItemAutomationPeer::GetAutomationControlTypeCore() { return Type::MenuItem; }

    MenuFlyoutItemAutomationPeer::Object MenuFlyoutItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::Invoke ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
}
#endif
