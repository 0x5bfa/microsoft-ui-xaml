// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.AutomationPeerAnnotation.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AutomationPeerAnnotation::AutomationPeerAnnotation(Automation::AnnotationType type, Peers::AutomationPeer const& peer )
    {
            Type(type);
            if (peer) Peer(peer);
        }
}
