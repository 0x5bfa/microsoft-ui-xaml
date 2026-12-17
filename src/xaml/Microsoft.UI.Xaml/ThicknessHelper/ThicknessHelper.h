// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ThicknessHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ThicknessHelper : ThicknessHelperT<ThicknessHelper>
    {
        static Xaml::Thickness FromLengths(double l, double t, double r, double b) { return { l, t, r, b }; }
        static Xaml::Thickness FromUniformLength(double value) { return { value, value, value, value }; }
    };
}
