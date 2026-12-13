// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ToggleButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ToggleButton : generated::ToggleButtonT<ToggleButton>
    {
        Peer OnCreateAutomationPeer() override;
        void OnToggle();
        void invoke() override;
        Object initial(Property const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
    };
}
