// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.MediaTransportControlsAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    MediaTransportControlsAutomationPeer::MediaTransportControlsAutomationPeer(Controls::MediaTransportControls const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    hstring MediaTransportControlsAutomationPeer::GetClassNameCore() { return L"MediaTransportControls"; }

    MediaTransportControlsAutomationPeer::Type MediaTransportControlsAutomationPeer::GetAutomationControlTypeCore() { return Type::Custom; }
}
