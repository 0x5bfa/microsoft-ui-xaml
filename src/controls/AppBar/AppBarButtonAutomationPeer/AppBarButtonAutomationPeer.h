// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AppBarButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AppBarButtonAutomationPeer : AppBarButtonAutomationPeerT<AppBarButtonAutomationPeer, ButtonAutomationPeer>
    {
        using PeerBase = AppBarButtonAutomationPeerT<AppBarButtonAutomationPeer, ButtonAutomationPeer>;
        explicit AppBarButtonAutomationPeer(Controls::AppBarButton const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        hstring GetNameCore() override;
        hstring GetLocalizedControlTypeCore() override;
        hstring GetAcceleratorKeyCore() override;
        bool IsKeyboardFocusableCore() override;
        Object GetPatternCore(Pattern const&) override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand();
        void Collapse();
    };
}
