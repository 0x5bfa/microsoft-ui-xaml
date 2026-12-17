// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_MENUFLYOUTPEERS)
    hstring ToggleMenuFlyoutItemAutomationPeer::GetNameCore() { return item_name(Owner(), FrameworkElementAutomationPeer::GetNameCore()); }
    hstring ToggleMenuFlyoutItemAutomationPeer::GetAcceleratorKeyCore()
    {
        return accelerator(Owner(), FrameworkElementAutomationPeer::GetAcceleratorKeyCore());
    }

    int32_t ToggleMenuFlyoutItemAutomationPeer::GetPositionInSetCore() { return menu_index(Owner(), true); }
    int32_t ToggleMenuFlyoutItemAutomationPeer::GetSizeOfSetCore() { return menu_index(Owner(), false); }

    void ToggleMenuFlyoutItemAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }

    Automation::ToggleState ToggleMenuFlyoutItemAutomationPeer::ToggleState()
    {
        return Owner().as<Controls::ToggleMenuFlyoutItem>().IsChecked() ?
            Automation::ToggleState::On : Automation::ToggleState::Off;
    }
#else
#include "Automation.Peers.ToggleMenuFlyoutItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ToggleMenuFlyoutItemAutomationPeer::ToggleMenuFlyoutItemAutomationPeer(Controls::ToggleMenuFlyoutItem const& value) { owner = value; }

    ToggleMenuFlyoutItemAutomationPeer::Type ToggleMenuFlyoutItemAutomationPeer::GetAutomationControlTypeCore() { return Type::MenuItem; }

    ToggleMenuFlyoutItemAutomationPeer::Object ToggleMenuFlyoutItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::Toggle ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
}
#endif
