// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.TeachingTipAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    // IWindowProvider is supplied by the peer implementation, not the public IDL.
    struct TeachingTipAutomationPeer : TeachingTipAutomationPeerT<TeachingTipAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IWindowProvider>
    {
        explicit TeachingTipAutomationPeer(Controls::TeachingTip const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return IsModal() ? Type::Window : Type::Pane; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::TeachingTip>()); }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Window && IsModal()) return get_strong().as<Object>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

        Automation::WindowInteractionState InteractionState();
        bool IsModal() { auto tip = Tip(); return tip && tip.IsLightDismissEnabled(); }
        bool IsTopmost() { auto tip = Tip(); return tip && tip.IsOpen(); }
        bool Maximizable() { return false; }
        bool Minimizable() { return false; }
        Automation::WindowVisualState VisualState() { return Automation::WindowVisualState::Normal; }
        void Close() { if (auto tip = Tip()) tip.IsOpen(false); }
        void SetVisualState(Automation::WindowVisualState const& value)
        {
            if (value != Automation::WindowVisualState::Normal) throw hresult_illegal_method_call();
        }
        bool WaitForInputIdle(int32_t)
        {
            auto state = InteractionState();
            return state == Automation::WindowInteractionState::ReadyForUserInteraction ||
                state == Automation::WindowInteractionState::BlockedByModalWindow;
        }

    private:
        Controls::TeachingTip Tip() { return Owner().try_as<Controls::TeachingTip>(); }
    };
}
