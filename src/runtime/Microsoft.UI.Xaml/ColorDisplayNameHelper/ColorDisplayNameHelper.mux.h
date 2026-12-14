// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ColorDisplayNameHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ColorDisplayNameHelper
    {
        static hstring ToDisplayName(winrt::Windows::UI::Color const& color)
        {
            return winrt::Windows::UI::ColorHelper::ToDisplayName(color);
        }
    };
}
