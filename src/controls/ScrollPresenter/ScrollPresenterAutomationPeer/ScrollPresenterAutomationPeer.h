// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "automation/peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "controls/ScrollViewer/ScrollViewerAutomationPeer/ScrollProvider.h"
#include "Automation.Peers.ScrollPresenterAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ScrollPresenterAutomationPeer : ScrollProvider<
        ScrollPresenterAutomationPeerT<ScrollPresenterAutomationPeer, FrameworkElementAutomationPeer,
            Automation::Provider::IScrollProvider>, Controls::Primitives::ScrollPresenter>
    {
        using ScrollProvider::ScrollProvider;
        hstring GetClassNameCore() override;
    };
}
