// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ToggleButtonAutomationPeer/ToggleButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarMenuButton/InkToolbarMenuButton.mux.h"
#include "Automation.Peers.InkToolbarMenuButtonAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkToolbarMenuButtonAutomationPeer : InkToolbarMenuButtonAutomationPeerT<InkToolbarMenuButtonAutomationPeer, ToggleButtonAutomationPeer>
    {
        using PeerBase = InkToolbarMenuButtonAutomationPeerT<InkToolbarMenuButtonAutomationPeer, ToggleButtonAutomationPeer>;
        InkToolbarMenuButtonAutomationPeer(Controls::InkToolbarMenuButton const& owner)
            : PeerBase(owner)
        {
            // Cache here (UI thread); a resource lookup from a UIA callback can fail-fast.
            try
            {
                m_persistentName = ink::String(L"InkToolbarStencilButtonName");
            }
            catch (winrt::hresult_error const& e)
            {
                ink::Log(e.code(), L"menu button accessibility resource lookup");
            }
            try { m_nameFormat = ink::String(L"InkToolbarStencilButtonNameFormat"); }
            catch (...) { m_nameFormat = L"%1!s!, %2!s!"; }
        }

        // IAutomationPeerOverrides
        winrt::Windows::Foundation::IInspectable GetPatternCore(Automation::Peers::PatternInterface const& patternInterface) override
        {
            if (patternInterface == Automation::Peers::PatternInterface::ExpandCollapse)
            {
                if (auto owner = GetImpl(); owner && HasDropDown(*owner))
                {
                    return get_strong().as<Object>();
                }
                return nullptr;
            }
            if (patternInterface == Automation::Peers::PatternInterface::Toggle)
            {
                return make<MenuToggle>(Owner().as<Controls::InkToolbarMenuButton>()).as<Object>();
            }
            return __super::GetPatternCore(patternInterface);
        }

        Automation::Peers::AutomationControlType GetAutomationControlTypeCore() override
        {
            // Like ToggleSplitButton: a toggle that also opens a dropdown is a split button, since a Button
            // must not expose both Toggle and ExpandCollapse.
            if (auto owner = GetImpl(); owner && HasDropDown(*owner))
            {
                return Automation::Peers::AutomationControlType::SplitButton;
            }
            return Automation::Peers::AutomationControlType::Button;
        }

        hstring GetNameCore() override
        {
            auto name = __super::GetNameCore();
            if (auto owner = GetImpl(); owner && owner->MenuKind() == Controls::InkToolbarMenuKind::Stencil && !m_persistentName.empty())
            {
                return name.empty() ? m_persistentName
                    : ink::Format(m_nameFormat, m_persistentName.c_str(), name.c_str());
            }
            return name;
        }

        // IExpandCollapseProvider
        Automation::ExpandCollapseState ExpandCollapseState()
        {
            if (auto owner = GetImpl())
            {
                if (owner->IsL3Open())
                {
                    return Automation::ExpandCollapseState::Expanded;
                }
                if (owner->HasL3())
                {
                    return Automation::ExpandCollapseState::Collapsed;
                }
            }
            return Automation::ExpandCollapseState::LeafNode;
        }

        void Expand()
        {
            if (auto owner = GetImpl(); owner && owner->HasL3())
            {
                owner->OpenL3();
            }
        }

        void Collapse()
        {
            if (auto owner = GetImpl())
            {
                owner->CloseL3();
            }
        }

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
        static bool HasDropDown(Controls::implementation::InkToolbarMenuButton& owner)
        {
            return owner.HasL3() || owner.IsL3Open();
        }

        com_ptr<Controls::implementation::InkToolbarMenuButton> GetImpl()
        {
            com_ptr<Controls::implementation::InkToolbarMenuButton> impl;
            if (auto button = Owner().try_as<Controls::InkToolbarMenuButton>())
            {
                impl = winrt::get_self<Controls::implementation::InkToolbarMenuButton>(button)->get_strong();
            }
            return impl;
        }
    };
}
