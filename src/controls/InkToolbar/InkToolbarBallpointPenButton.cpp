// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InkToolbarBallpointPenButton.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InkToolbarBallpointPenButton::InkToolbarBallpointPenButton()
    {
            initialize(MinStrokeWidthDescriptor, box_value(1.0));
            initialize(MaxStrokeWidthDescriptor, box_value(24.0));
            initialize(SelectedStrokeWidthDescriptor, box_value(2.0));
            SetToolKind(Controls::InkToolbarTool::BallpointPen);
            initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::InkToolbarBallpointPenButton>())));
        }

    winrt::hstring InkToolbarBallpointPenButton::GetLocalizedToolName()
    {
            return ink::String(L"InkToolbarBallpointPenButtonName");
        }

    winrt::hstring InkToolbarBallpointPenButton::GetFlyoutName()
    {
            return ink::String(L"InkToolbarBallpointPenFlyoutName");
        }

    winrt::Windows::UI::Input::Inking::InkDrawingAttributes InkToolbarBallpointPenButton::CreateInkDrawingAttributes()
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
}
