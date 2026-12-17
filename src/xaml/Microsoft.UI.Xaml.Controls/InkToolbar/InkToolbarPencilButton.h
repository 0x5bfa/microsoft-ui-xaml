// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarPencilButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarPencilButton : generated::InkToolbarPencilButtonT<InkToolbarPencilButton>
    {
        InkToolbarPencilButton();

        winrt::hstring GetLocalizedToolName() override;

        winrt::hstring GetFlyoutName() override;

        // UWP InkToolbarPencilButton::CreateInkDrawingAttributes: pencil-specific attributes.
        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes() override;
    };
}
