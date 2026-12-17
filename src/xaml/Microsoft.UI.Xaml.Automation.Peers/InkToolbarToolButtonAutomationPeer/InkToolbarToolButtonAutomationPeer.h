// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RadioButtonAutomationPeer/RadioButtonAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarToolButton.h"
#include "Automation.Peers.InkToolbarToolButtonAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkToolbarToolButtonAutomationPeer : InkToolbarToolButtonAutomationPeerT<InkToolbarToolButtonAutomationPeer, RadioButtonAutomationPeer>
    {
        using PeerBase = InkToolbarToolButtonAutomationPeerT<InkToolbarToolButtonAutomationPeer, RadioButtonAutomationPeer>;
        InkToolbarToolButtonAutomationPeer(Controls::InkToolbarToolButton const& owner);

        // IAutomationPeerOverrides
        winrt::Windows::Foundation::IInspectable GetPatternCore(Automation::Peers::PatternInterface const& patternInterface) override;

        Automation::Peers::AutomationControlType GetAutomationControlTypeCore() override;

        hstring GetLocalizedControlTypeCore() override;

        hstring GetHelpTextCore() override;

        hstring GetNameCore() override;

        // IExpandCollapseProvider
        Automation::ExpandCollapseState ExpandCollapseState();

        void Expand();

        void Collapse();

    private:
        // A dropdown that is open keeps its ExpandCollapse provider until it closes, even if its content went away.
        static bool HasDropDown(Controls::implementation::InkToolbarToolButton& owner);

        bool m_isBuiltInPen;
        winrt::hstring m_colorPaletteHint;
        winrt::hstring m_toolButtonControlType;
        winrt::hstring m_selectedStateName;
        winrt::hstring m_selectedNameFormat;
        winrt::hstring m_helpTextFormat;

        com_ptr<Controls::implementation::InkToolbarToolButton> GetImpl();
    };
}
