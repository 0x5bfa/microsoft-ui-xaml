// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.DesktopAcrylicBackdrop.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    DesktopAcrylicBackdrop::Controller DesktopAcrylicBackdrop::create_controller()
    {
            return UI::Composition::SystemBackdrops::DesktopAcrylicController().as<Controller>();
        }
}
