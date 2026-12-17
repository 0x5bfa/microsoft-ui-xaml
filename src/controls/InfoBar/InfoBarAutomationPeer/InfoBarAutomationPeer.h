// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.InfoBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InfoBarAutomationPeer : generated::InfoBarAutomationPeerT<InfoBarAutomationPeer>
    {
        explicit InfoBarAutomationPeer(Controls::InfoBar const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;

        void Notify(bool open, Controls::InfoBarSeverity severity, hstring const& text);
    };
}
