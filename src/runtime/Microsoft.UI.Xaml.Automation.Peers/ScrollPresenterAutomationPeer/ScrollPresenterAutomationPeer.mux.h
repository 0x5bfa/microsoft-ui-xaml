// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ScrollViewerAutomationPeer/ScrollProvider.h"
#include "Automation.Peers.ScrollPresenterAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ScrollPresenterAutomationPeer : ScrollProvider<
        ScrollPresenterAutomationPeerT<ScrollPresenterAutomationPeer, FrameworkElementAutomationPeer,
            Automation::Provider::IScrollProvider>, Controls::Primitives::ScrollPresenter>
    {
        using ScrollProvider::ScrollProvider;
        hstring GetClassNameCore() override { return L"ScrollPresenter"; }
    };
}
