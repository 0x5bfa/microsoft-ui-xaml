// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AnimatedVisualPlayerAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AnimatedVisualPlayerAutomationPeer : generated::AnimatedVisualPlayerAutomationPeerT<AnimatedVisualPlayerAutomationPeer>
    {
        explicit AnimatedVisualPlayerAutomationPeer(Controls::AnimatedVisualPlayer const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Image; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::AnimatedVisualPlayer>()); }
    };
}
