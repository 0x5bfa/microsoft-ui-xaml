// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarCustomPenButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarCustomPenButton : generated::InkToolbarCustomPenButtonT<InkToolbarCustomPenButton>
    {
        InkToolbarCustomPenButton()
        {
            initialize(MinStrokeWidthDescriptor, box_value(1.0));
            initialize(MaxStrokeWidthDescriptor, box_value(10.0));
            initialize(SelectedStrokeWidthDescriptor, box_value(5.0));
            SetToolKind(Controls::InkToolbarTool::CustomPen);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarCustomPenButton>())));
        }

        // UWP InkToolbarCustomPenButton::CreateInkDrawingAttributes: delegate to the attached custom pen,
        // passing the currently selected brush and the resolved stroke width.
        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes() override
        {
            if (auto customPen = CustomPen())
            {
                auto penButton = self().as<Controls::InkToolbarPenButton>();
                float w = InkToolbarPenButton::DetermineStrokeWidth(penButton);
                return customPen.CreateInkDrawingAttributes(SelectedBrush(), w);
            }
            return nullptr;
        }
    };
}
