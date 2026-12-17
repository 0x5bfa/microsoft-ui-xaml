// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.InkCanvasAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkCanvasAutomationPeer : generated::InkCanvasAutomationPeerT<InkCanvasAutomationPeer>
    {
        explicit InkCanvasAutomationPeer(Controls::InkCanvas const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Rect GetBoundingRectangleCore() override;
        bool IsOffscreenCore() override;
    };
}
