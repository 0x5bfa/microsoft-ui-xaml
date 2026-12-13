// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#if __has_include("ColorDisplayNameHelper.g.h")
#include "ColorDisplayNameHelper.g.h"
#endif

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ColorDisplayNameHelper
#if __has_include("ColorDisplayNameHelper.g.h")
        : ColorDisplayNameHelperT<ColorDisplayNameHelper>
#endif
    {
        static hstring ToDisplayName(winrt::Windows::UI::Color const& color)
        {
            return winrt::Windows::UI::ColorHelper::ToDisplayName(color);
        }
    };
}
