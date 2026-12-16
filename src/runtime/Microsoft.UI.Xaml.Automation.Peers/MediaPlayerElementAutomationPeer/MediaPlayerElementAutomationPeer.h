// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.MediaPlayerElementAutomationPeer.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaStrings.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct MediaPlayerElementAutomationPeer : generated::MediaPlayerElementAutomationPeerT<MediaPlayerElementAutomationPeer>
    {
        explicit MediaPlayerElementAutomationPeer(Controls::MediaPlayerElement const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        hstring GetClassNameCore() override { return L"MediaPlayerElementAutomationPeer"; }
        hstring GetLocalizedControlTypeCore() override { return mux::runtime::media::resource(5338, L"media player"); }
    };
}
