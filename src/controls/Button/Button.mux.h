// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Button.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Button : generated::ButtonT<Button>
    {
        Peer OnCreateAutomationPeer() override;
        void clicked() override;
    };
}
