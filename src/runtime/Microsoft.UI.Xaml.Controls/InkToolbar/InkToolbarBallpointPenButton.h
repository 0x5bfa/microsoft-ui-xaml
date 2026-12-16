// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "Controls.InkToolbarBallpointPenButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InkToolbarBallpointPenButton : generated::InkToolbarBallpointPenButtonT<InkToolbarBallpointPenButton>
    {
        InkToolbarBallpointPenButton()
        {
            initialize(MinStrokeWidthDescriptor, box_value(1.0));
            initialize(MaxStrokeWidthDescriptor, box_value(24.0));
            initialize(SelectedStrokeWidthDescriptor, box_value(2.0));
            SetToolKind(Controls::InkToolbarTool::BallpointPen);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarBallpointPenButton>())));
        }

        winrt::hstring GetLocalizedToolName() override
        {
            return ink::String(L"InkToolbarBallpointPenButtonName");
        }

        winrt::hstring GetFlyoutName() override
        {
            return ink::String(L"InkToolbarBallpointPenFlyoutName");
        }

        // UWP InkToolbarBallpointPenButton::CreateInkDrawingAttributes: solid color, circle tip.
        winrt::Windows::UI::Input::Inking::InkDrawingAttributes CreateInkDrawingAttributes() override
        {
            auto attrs = winrt::Windows::UI::Input::Inking::InkDrawingAttributes();
            if (auto solid = SelectedBrush().try_as<Xaml::Media::SolidColorBrush>())
            {
                attrs.Color(solid.Color());
            }
            auto penButton = self().as<Controls::InkToolbarPenButton>();
            float w = InkToolbarPenButton::DetermineStrokeWidth(penButton);
            attrs.Size({ w, w });
            attrs.PenTip(winrt::Windows::UI::Input::Inking::PenTipShape::Circle);
            return attrs;
        }
    };
}
