// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DOCUMENTPEERS)
    HyperlinkButton::Peer HyperlinkButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::HyperlinkButtonAutomationPeer(self().as<Controls::HyperlinkButton>());
    }

    void HyperlinkButton::clicked()
    {
        if (auto uri = NavigateUri()) winrt::Windows::System::Launcher::LaunchUriAsync(uri);
    }
#else
#include "Controls.HyperlinkButton.factory.g.inl"
#endif
