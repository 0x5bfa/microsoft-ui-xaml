// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TimePickerFlyoutPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TimePickerFlyoutPresenter : generated::TimePickerFlyoutPresenterT<TimePickerFlyoutPresenter>
    {
        Peer OnCreateAutomationPeer() override;
        static bool DefaultIsDefaultShadowEnabled();
        Visual default_content() override;
        mux::runtime::tracker_ref<Visual> panel{ tracking };
    };
}
