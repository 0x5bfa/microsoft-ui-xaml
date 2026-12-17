// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.MediaPlayerElementAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    MediaPlayerElementAutomationPeer::MediaPlayerElementAutomationPeer(Controls::MediaPlayerElement const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    hstring MediaPlayerElementAutomationPeer::GetClassNameCore() { return L"MediaPlayerElementAutomationPeer"; }

    hstring MediaPlayerElementAutomationPeer::GetLocalizedControlTypeCore() { return mux::runtime::media::resource(5338, L"media player"); }
}
