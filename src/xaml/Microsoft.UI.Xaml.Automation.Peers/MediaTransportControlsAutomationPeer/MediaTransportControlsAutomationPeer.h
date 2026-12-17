// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.MediaTransportControlsAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct MediaTransportControlsAutomationPeer : generated::MediaTransportControlsAutomationPeerT<MediaTransportControlsAutomationPeer>
    {
        explicit MediaTransportControlsAutomationPeer(Controls::MediaTransportControls const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
    };
}
