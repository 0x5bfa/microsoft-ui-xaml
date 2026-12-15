// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarCustomToolButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarCustomToolButton : generated::InkToolbarCustomToolButtonT<InkToolbarCustomToolButton>
    {
        InkToolbarCustomToolButton()
        {
            SetToolKind(Controls::InkToolbarTool::CustomTool);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarCustomToolButton>())));
        }

    };
}
