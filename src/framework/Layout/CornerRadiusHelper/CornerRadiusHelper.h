// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CornerRadiusHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct CornerRadiusHelper : CornerRadiusHelperT<CornerRadiusHelper>
    {
        static Xaml::CornerRadius FromRadii(double tl, double tr, double br, double bl);
        static Xaml::CornerRadius FromUniformRadius(double radius);
    };
}
