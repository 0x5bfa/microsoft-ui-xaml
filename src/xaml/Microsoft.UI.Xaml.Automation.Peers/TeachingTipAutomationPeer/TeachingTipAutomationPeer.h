// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "Automation.Peers.TeachingTipAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    // IWindowProvider is supplied by the peer implementation, not the public IDL.
    struct TeachingTipAutomationPeer : TeachingTipAutomationPeerT<TeachingTipAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IWindowProvider>
    {
        explicit TeachingTipAutomationPeer(Controls::TeachingTip const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        Object GetPatternCore(Pattern const& pattern) override;

        Automation::WindowInteractionState InteractionState();
        bool IsModal();
        bool IsTopmost();
        bool Maximizable();
        bool Minimizable();
        Automation::WindowVisualState VisualState();
        void Close();
        void SetVisualState(Automation::WindowVisualState const& value);
        bool WaitForInputIdle(int32_t);

    private:
        Controls::TeachingTip Tip();
    };
}
