// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.FrameworkElementAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct FrameworkElementAutomationPeer : generated::FrameworkElementAutomationPeerT<FrameworkElementAutomationPeer>
    {
        FrameworkElementAutomationPeer() = default;
        explicit FrameworkElementAutomationPeer(Xaml::FrameworkElement const& value) { owner = value; }
        static Peers::AutomationPeer FromElement(Xaml::UIElement const&);
        static Peers::AutomationPeer CreatePeerForElement(Xaml::UIElement const&);
        Xaml::UIElement Owner() { return owner.get(); }
    };
}
