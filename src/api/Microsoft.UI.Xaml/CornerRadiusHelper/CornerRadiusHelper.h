// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CornerRadiusHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct CornerRadiusHelper : CornerRadiusHelperT<CornerRadiusHelper>
    {
        static Xaml::CornerRadius FromRadii(double tl, double tr, double br, double bl)
        {
            if (!(tl >= 0 && tr >= 0 && br >= 0 && bl >= 0)) throw hresult_invalid_argument();
            return { tl, tr, br, bl };
        }
        static Xaml::CornerRadius FromUniformRadius(double radius) { return FromRadii(radius, radius, radius, radius); }
    };
}
