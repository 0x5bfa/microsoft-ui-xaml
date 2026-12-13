// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.InkCanvasAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkCanvasAutomationPeer : generated::InkCanvasAutomationPeerT<InkCanvasAutomationPeer>
    {
        explicit InkCanvasAutomationPeer(Controls::InkCanvas const& value) { owner = value; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::InkCanvas>()); }
        Type GetAutomationControlTypeCore() override { return Type::Pane; }
        Rect GetBoundingRectangleCore() override;
        bool IsOffscreenCore() override;
    };
}
