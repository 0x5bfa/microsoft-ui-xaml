// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AppBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AppBarAutomationPeer : generated::AppBarAutomationPeerT<AppBarAutomationPeer>
    {
        explicit AppBarAutomationPeer(Controls::AppBar const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"ApplicationBar"; }
        Type GetAutomationControlTypeCore() override
        {
            auto type = FrameworkElementAutomationPeer::GetAutomationControlTypeCore();
            return type == Type::Custom ? Type::AppBar : type;
        }
        Object GetPatternCore(Pattern const&) override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand();
        void Collapse();
        Automation::ToggleState ToggleState();
        void Toggle();

        // An open AppBar reports a topmost modal window with a fixed visual
        // state. As in the original provider, Window commands do not resize
        // or dismiss the bar. ExpandCollapse owns that operation.
        bool IsModal() { return true; }
        bool IsTopmost() { return true; }
        bool Maximizable() { return false; }
        bool Minimizable() { return false; }
        Automation::WindowInteractionState InteractionState() { return Automation::WindowInteractionState::Running; }
        Automation::WindowVisualState VisualState() { return Automation::WindowVisualState::Normal; }
        void Close() { tracking.check_thread(); }
        void SetVisualState(Automation::WindowVisualState const&) { tracking.check_thread(); }
        bool WaitForInputIdle(int32_t) { tracking.check_thread(); return false; }
    };
}
