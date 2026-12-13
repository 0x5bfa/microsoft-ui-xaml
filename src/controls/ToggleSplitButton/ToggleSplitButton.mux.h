// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ToggleSplitButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ToggleSplitButton : generated::ToggleSplitButtonT<ToggleSplitButton>
    {
        ToggleSplitButton();
        Peer OnCreateAutomationPeer() override;
        void primary_click() override;
        bool checked() override { return IsChecked(); }
        void replaced(Property const&, Object const&, Object const&) override;
    };
}
