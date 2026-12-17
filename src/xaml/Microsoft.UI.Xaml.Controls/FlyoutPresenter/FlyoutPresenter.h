// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FlyoutPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FlyoutPresenter : generated::FlyoutPresenterT<FlyoutPresenter>
    {
        static bool DefaultIsDefaultShadowEnabled();

        Peer OnCreateAutomationPeer() override;

        void OnApplyTemplate() override;
    };
}
