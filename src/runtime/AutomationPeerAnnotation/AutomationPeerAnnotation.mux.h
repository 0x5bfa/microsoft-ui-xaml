// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AutomationPeerAnnotation.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AutomationPeerAnnotation : generated::AutomationPeerAnnotationT<AutomationPeerAnnotation>
    {
        AutomationPeerAnnotation() = default;
        explicit AutomationPeerAnnotation(Automation::AnnotationType type, Peers::AutomationPeer const& peer = nullptr)
        {
            Type(type);
            if (peer) Peer(peer);
        }
    };
}
