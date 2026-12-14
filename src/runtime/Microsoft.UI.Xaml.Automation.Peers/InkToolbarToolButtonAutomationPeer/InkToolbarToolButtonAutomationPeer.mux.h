// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/RadioButtonAutomationPeer/RadioButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbarToolButton/InkToolbarToolButton.mux.h"
#include "Automation.Peers.InkToolbarToolButtonAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkToolbarToolButtonAutomationPeer : InkToolbarToolButtonAutomationPeerT<InkToolbarToolButtonAutomationPeer, RadioButtonAutomationPeer>
    {
        using PeerBase = InkToolbarToolButtonAutomationPeerT<InkToolbarToolButtonAutomationPeer, RadioButtonAutomationPeer>;
        InkToolbarToolButtonAutomationPeer(Controls::InkToolbarToolButton const& owner)
            : PeerBase(owner),
              m_isBuiltInPen(owner.ToolKind() == Controls::InkToolbarTool::BallpointPen ||
                  owner.ToolKind() == Controls::InkToolbarTool::Pencil ||
                  owner.ToolKind() == Controls::InkToolbarTool::Highlighter)
        {
            // Cache every string here (UI thread); a resource lookup from a UIA callback can fail-fast.
            if (m_isBuiltInPen)
            {
                try
                {
                    m_colorPaletteHint = ink::String(L"InkToolbarColorPaletteHelpText");
                }
                catch (winrt::hresult_error const& e)
                {
                    ink::Log(e.code(), L"pen button accessibility resource lookup");
                }
            }

            try { m_toolButtonControlType = ink::String(L"InkToolbarToolButtonControlTypeName"); }
            catch (...) {}
            try { m_selectedStateName = ink::String(L"InkToolbarToolButtonSelectedStateName"); }
            catch (...) { m_selectedStateName = L"selected"; }
            try { m_selectedNameFormat = ink::String(L"InkToolbarToolButtonSelectedNameFormat"); }
            catch (...) { m_selectedNameFormat = L"%1!s!, %2!s!"; }
            try { m_helpTextFormat = ink::String(L"InkToolbarToolButtonHelpTextFormat"); }
            catch (...) { m_helpTextFormat = L"%1!s!, %2!s!"; }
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
            return __super::GetPatternCore(patternInterface);
        }

        Automation::Peers::AutomationControlType GetAutomationControlTypeCore() override
        {
            // A tool that opens a dropdown (built-in pens, eraser, custom tools/pens with configuration
            // content) uses the standard Button role so Narrator announces its expand/collapse state. A tool
            // without one keeps UWP's Custom role, since a Button needs Invoke, Toggle or ExpandCollapse.
            if (auto owner = GetImpl(); owner && HasDropDown(*owner))
            {
                return Automation::Peers::AutomationControlType::Button;
            }
            return Automation::Peers::AutomationControlType::Custom;
        }

        hstring GetLocalizedControlTypeCore() override
        {
            if (auto owner = GetImpl(); owner && HasDropDown(*owner))
            {
                return __super::GetLocalizedControlTypeCore();
            }

            // UWP overrides this because the Custom control type would make Narrator read out "custom";
            // the actual value of IDS_INKTOOLBAR_TOOL_BUTTON_CONTROLTYPE_NAME is "button" (per the UWP source).
            return m_toolButtonControlType.empty() ? __super::GetLocalizedControlTypeCore() : m_toolButtonControlType;
        }

        hstring GetHelpTextCore() override
        {
            auto helpText = __super::GetHelpTextCore();
            if (m_isBuiltInPen && !m_colorPaletteHint.empty())
            {
                return helpText.empty() ? m_colorPaletteHint
                    : ink::Format(m_helpTextFormat, helpText.c_str(), m_colorPaletteHint.c_str());
            }
            return helpText;
        }

        hstring GetNameCore() override
        {
            auto name = __super::GetNameCore();

            // Neither the Button nor the Custom role makes Narrator announce the checked tool, so fold
            // "selected" into the active tool's name to guarantee the current tool is announced.
            if (auto toggle = Owner().try_as<Controls::Primitives::ToggleButton>())
            {
                if (auto checked = toggle.IsChecked(); checked && checked.Value() && !m_selectedStateName.empty())
                {
                    name = name.empty() ? m_selectedStateName
                                        : ink::Format(m_selectedNameFormat, name.c_str(), m_selectedStateName.c_str());
                }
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

    private:
        // A dropdown that is open keeps its ExpandCollapse provider until it closes, even if its content went away.
        static bool HasDropDown(Controls::implementation::InkToolbarToolButton& owner)
        {
            return owner.HasL3() || owner.IsL3Open();
        }

        bool m_isBuiltInPen;
        winrt::hstring m_colorPaletteHint;
        winrt::hstring m_toolButtonControlType;
        winrt::hstring m_selectedStateName;
        winrt::hstring m_selectedNameFormat;
        winrt::hstring m_helpTextFormat;

        com_ptr<Controls::implementation::InkToolbarToolButton> GetImpl()
        {
            com_ptr<Controls::implementation::InkToolbarToolButton> impl;
            if (auto button = Owner().try_as<Controls::InkToolbarToolButton>())
            {
                impl = winrt::get_self<Controls::implementation::InkToolbarToolButton>(button)->get_strong();
            }
            return impl;
        }
    };
}
