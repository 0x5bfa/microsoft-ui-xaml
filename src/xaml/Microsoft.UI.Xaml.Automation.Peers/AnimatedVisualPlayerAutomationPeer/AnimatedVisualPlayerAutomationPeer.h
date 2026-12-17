// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AnimatedVisualPlayerAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AnimatedVisualPlayerAutomationPeer : generated::AnimatedVisualPlayerAutomationPeerT<AnimatedVisualPlayerAutomationPeer>
    {
        explicit AnimatedVisualPlayerAutomationPeer(Controls::AnimatedVisualPlayer const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
    };
}
