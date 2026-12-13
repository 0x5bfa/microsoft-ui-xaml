// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.DesktopAcrylicBackdrop.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct DesktopAcrylicBackdrop : generated::DesktopAcrylicBackdropT<DesktopAcrylicBackdrop>
    {
    private:
        Controller create_controller() override
        {
            return UI::Composition::SystemBackdrops::DesktopAcrylicController().as<Controller>();
        }
    };
}
