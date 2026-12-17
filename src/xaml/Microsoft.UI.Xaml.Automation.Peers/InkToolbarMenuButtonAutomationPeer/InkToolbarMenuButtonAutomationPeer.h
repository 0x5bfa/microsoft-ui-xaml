// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ToggleButtonAutomationPeer/ToggleButtonAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarMenuButton.h"
#include "Automation.Peers.InkToolbarMenuButtonAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkToolbarMenuButtonAutomationPeer : InkToolbarMenuButtonAutomationPeerT<InkToolbarMenuButtonAutomationPeer, ToggleButtonAutomationPeer>
    {
        using PeerBase = InkToolbarMenuButtonAutomationPeerT<InkToolbarMenuButtonAutomationPeer, ToggleButtonAutomationPeer>;
        InkToolbarMenuButtonAutomationPeer(Controls::InkToolbarMenuButton const& owner);

        // IAutomationPeerOverrides
        winrt::Windows::Foundation::IInspectable GetPatternCore(Automation::Peers::PatternInterface const& patternInterface) override;

        Automation::Peers::AutomationControlType GetAutomationControlTypeCore() override;

        hstring GetNameCore() override;

        // IExpandCollapseProvider
        Automation::ExpandCollapseState ExpandCollapseState();

        void Expand();

        void Collapse();

        // IToggleProvider
        struct MenuToggle : winrt::implements<MenuToggle, Automation::Provider::IToggleProvider>
        {
            explicit MenuToggle(Controls::InkToolbarMenuButton const& button) : m_button(button) {}

            Automation::ToggleState ToggleState()
            {
                if (auto button = m_button.get())
                {
                    auto value = button.IsChecked();
                    if (!value) return Automation::ToggleState::Indeterminate;
                    return value.Value() ? Automation::ToggleState::On : Automation::ToggleState::Off;
                }
                throw hresult_error(HRESULT(0x80040201));
            }

            void Toggle()
            {
                auto button = m_button.get();
                if (!button) throw hresult_error(HRESULT(0x80040201));
                if (!button.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
                winrt::get_self<Controls::implementation::InkToolbarMenuButton>(button)->ToggleFromAutomation(ToggleState() != Automation::ToggleState::On);
            }
            weak_ref<Controls::InkToolbarMenuButton> m_button;
        };

    private:
        winrt::hstring m_persistentName;
        winrt::hstring m_nameFormat;

        // A dropdown that is open keeps its ExpandCollapse provider until it closes, even if its content went away.
        static bool HasDropDown(Controls::implementation::InkToolbarMenuButton& owner);

        com_ptr<Controls::implementation::InkToolbarMenuButton> GetImpl();
    };
}
