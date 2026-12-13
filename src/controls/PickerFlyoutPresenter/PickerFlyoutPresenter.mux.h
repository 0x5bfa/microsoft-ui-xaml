// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PickerFlyoutPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PickerFlyoutPresenter : generated::PickerFlyoutPresenterT<PickerFlyoutPresenter>
    {
        Peer OnCreateAutomationPeer() override;
    };
}
