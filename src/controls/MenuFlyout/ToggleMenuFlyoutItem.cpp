// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_MENUFLYOUTITEM)
    ToggleMenuFlyoutItem::Peer ToggleMenuFlyoutItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::ToggleMenuFlyoutItemAutomationPeer(self().as<Controls::ToggleMenuFlyoutItem>());
    }

    void ToggleMenuFlyoutItem::invoke()
    {
        if (!enabled()) return;
        IsChecked(!IsChecked());
        MenuFlyoutItem::invoke();
    }

    void ToggleMenuFlyoutItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        MenuFlyoutItem::replaced(key, old, next);
        if (&key == &IsCheckedDescriptor)
        {
            update_state(true);
            if (Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
                if (auto current = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(self()))
                    current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(),
                        box_value(int32_t(unbox_value<bool>(old))), box_value(int32_t(unbox_value<bool>(next))));
        }
    }
#else
#include "Controls.ToggleMenuFlyoutItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    std::optional<bool> ToggleMenuFlyoutItem::check_state() { return IsChecked(); }
}
#endif
