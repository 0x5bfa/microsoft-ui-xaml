// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ScrollViewerAutomationPeer/ScrollProvider.h"
#include "Automation.Peers.ScrollViewerAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ScrollViewerAutomationPeer : ScrollProvider<generated::ScrollViewerAutomationPeerT<ScrollViewerAutomationPeer>, Controls::ScrollViewer>
    {
        using ScrollProvider::ScrollProvider;
        hstring GetClassNameCore() override { return L"ScrollViewer"; }
    };
}
