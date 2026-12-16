// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarRulerButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarRulerButton : generated::InkToolbarRulerButtonT<InkToolbarRulerButton>
    {
        InkToolbarRulerButton()
        {
            SetToggleKind(Controls::InkToolbarToggle::Ruler);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarRulerButton>())));
        }
    };
}
