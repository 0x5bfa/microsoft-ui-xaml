// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarBallpointPenButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarBallpointPenButton : generated::InkToolbarBallpointPenButtonT<InkToolbarBallpointPenButton>
    {
        InkToolbarBallpointPenButton();

        winrt::hstring GetLocalizedToolName() override;

        winrt::hstring GetFlyoutName() override;

        // UWP InkToolbarBallpointPenButton::CreateInkDrawingAttributes: solid color, circle tip.
        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes() override;
    };
}
