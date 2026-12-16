// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarCustomPen.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarCustomPen : generated::InkToolbarCustomPenT<InkToolbarCustomPen>
    {

        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes(Xaml::Media::Brush brush, double strokeWidth)
        {
            return overridable().CreateInkDrawingAttributesCore(brush, strokeWidth);
        }

        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributesCore(Xaml::Media::Brush brush, double strokeWidth)
        {
            // Default implementation: create standard drawing attributes with the given width.
            // Subclasses override this to customize pen behavior.
            auto attrs = winrt::Windows::UI::Input::Inking::InkDrawingAttributes();
            auto size = attrs.Size();
            size.Width = static_cast<float>(strokeWidth);
            size.Height = static_cast<float>(strokeWidth);
            attrs.Size(size);

            if (brush)
            {
                if (auto solidBrush = brush.try_as<Xaml::Media::SolidColorBrush>())
                {
                    attrs.Color(solidBrush.Color());
                }
            }

            return attrs;
        }
    };
}
