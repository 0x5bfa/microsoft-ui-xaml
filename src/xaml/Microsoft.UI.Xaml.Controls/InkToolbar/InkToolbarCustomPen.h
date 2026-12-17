// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarCustomPen.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarCustomPen : generated::InkToolbarCustomPenT<InkToolbarCustomPen>
    {

        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes(Xaml::Media::Brush brush, double strokeWidth);

        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributesCore(Xaml::Media::Brush brush, double strokeWidth);
    };
}
