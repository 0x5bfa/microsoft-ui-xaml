// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarPencilButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarPencilButton : generated::InkToolbarPencilButtonT<InkToolbarPencilButton>
    {
        InkToolbarPencilButton()
        {
            initialize(MinStrokeWidthDescriptor, box_value(1.0));
            initialize(MaxStrokeWidthDescriptor, box_value(24.0));
            initialize(SelectedStrokeWidthDescriptor, box_value(4.0));
            SetToolKind(Controls::InkToolbarTool::Pencil);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarPencilButton>())));
        }

        winrt::hstring GetLocalizedToolName() override
        {
            return ink::String(L"InkToolbarPencilButtonName");
        }

        winrt::hstring GetFlyoutName() override
        {
            return ink::String(L"InkToolbarPencilFlyoutName");
        }

        // UWP InkToolbarPencilButton::CreateInkDrawingAttributes: pencil-specific attributes.
        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes() override
        {
            auto attrs = winrt::Windows::UI::Input::Inking::InkDrawingAttributes::CreateForPencil();
            if (auto solid = SelectedBrush().try_as<Xaml::Media::SolidColorBrush>())
            {
                attrs.Color(solid.Color());
            }
            auto penButton = self().as<Controls::InkToolbarPenButton>();
            float w = InkToolbarPenButton::DetermineStrokeWidth(penButton);
            attrs.Size({ w, w });
            return attrs;
        }
    };
}
