// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarCustomToggleButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarCustomToggleButton : generated::InkToolbarCustomToggleButtonT<InkToolbarCustomToggleButton>
    {
        InkToolbarCustomToggleButton()
        {
            SetToggleKind(Controls::InkToolbarToggle::Custom);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarCustomToggleButton>())));
        }
    };
}
