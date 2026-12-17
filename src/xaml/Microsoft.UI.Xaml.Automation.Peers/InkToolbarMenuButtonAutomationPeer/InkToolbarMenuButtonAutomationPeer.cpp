// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.InkToolbarMenuButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    InkToolbarMenuButtonAutomationPeer::InkToolbarMenuButtonAutomationPeer(Controls::InkToolbarMenuButton const& owner) : PeerBase(owner)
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

    winrt::Windows::Foundation::IInspectable InkToolbarMenuButtonAutomationPeer::GetPatternCore(Automation::Peers::PatternInterface const& patternInterface)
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

    Automation::Peers::AutomationControlType InkToolbarMenuButtonAutomationPeer::GetAutomationControlTypeCore()
    {
            // Like ToggleSplitButton: a toggle that also opens a dropdown is a split button, since a Button
            // must not expose both Toggle and ExpandCollapse.
            if (auto owner = GetImpl(); owner && HasDropDown(*owner))
            {
                return Automation::Peers::AutomationControlType::SplitButton;
            }
            return Automation::Peers::AutomationControlType::Button;
        }

    hstring InkToolbarMenuButtonAutomationPeer::GetNameCore()
    {
            auto name = __super::GetNameCore();
            if (auto owner = GetImpl(); owner && owner->MenuKind() == Controls::InkToolbarMenuKind::Stencil && !m_persistentName.empty())
            {
                return name.empty() ? m_persistentName
                    : ink::Format(m_nameFormat, m_persistentName.c_str(), name.c_str());
            }
            return name;
        }

    Automation::ExpandCollapseState InkToolbarMenuButtonAutomationPeer::ExpandCollapseState()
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

    void InkToolbarMenuButtonAutomationPeer::Expand()
    {
            if (auto owner = GetImpl(); owner && owner->HasL3())
            {
                owner->OpenL3();
            }
        }

    void InkToolbarMenuButtonAutomationPeer::Collapse()
    {
            if (auto owner = GetImpl())
            {
                owner->CloseL3();
            }
        }

    bool InkToolbarMenuButtonAutomationPeer::HasDropDown(Controls::implementation::InkToolbarMenuButton& owner)
    {
            return owner.HasL3() || owner.IsL3Open();
        }

    com_ptr<Controls::implementation::InkToolbarMenuButton> InkToolbarMenuButtonAutomationPeer::GetImpl()
    {
            com_ptr<Controls::implementation::InkToolbarMenuButton> impl;
            if (auto button = Owner().try_as<Controls::InkToolbarMenuButton>())
            {
                impl = winrt::get_self<Controls::implementation::InkToolbarMenuButton>(button)->get_strong();
            }
            return impl;
        }
}
