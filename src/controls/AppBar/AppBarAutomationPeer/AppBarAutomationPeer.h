// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AppBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AppBarAutomationPeer : generated::AppBarAutomationPeerT<AppBarAutomationPeer>
    {
        explicit AppBarAutomationPeer(Controls::AppBar const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const&) override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand();
        void Collapse();
        Automation::ToggleState ToggleState();
        void Toggle();

        // An open AppBar reports a topmost modal window with a fixed visual
        // state. As in the original provider, Window commands do not resize
        // or dismiss the bar. ExpandCollapse owns that operation.
        bool IsModal();
        bool IsTopmost();
        bool Maximizable();
        bool Minimizable();
        Automation::WindowInteractionState InteractionState();
        Automation::WindowVisualState VisualState();
        void Close();
        void SetVisualState(Automation::WindowVisualState const&);
        bool WaitForInputIdle(int32_t);
    };
}
