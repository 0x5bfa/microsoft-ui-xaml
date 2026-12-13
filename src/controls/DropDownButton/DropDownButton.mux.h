// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DropDownButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DropDownButton : generated::DropDownButtonT<DropDownButton>
    {
        DropDownButton();
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void replaced(Property const&, Object const&, Object const&) override;
    private:
        Primitives::FlyoutBase::Opened_revoker opened;
        Primitives::FlyoutBase::Closed_revoker closed;
    };
}
