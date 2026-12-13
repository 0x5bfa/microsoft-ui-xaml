// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.HyperlinkButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct HyperlinkButton : generated::HyperlinkButtonT<HyperlinkButton>
    {
        Peer OnCreateAutomationPeer() override;
        void clicked() override;
    };
}
