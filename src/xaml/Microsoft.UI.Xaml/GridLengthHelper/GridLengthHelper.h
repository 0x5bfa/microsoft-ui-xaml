// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "GridLengthHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct GridLengthHelper : GridLengthHelperT<GridLengthHelper>
    {
        static GridLength Auto();
        static GridLength FromPixels(double value);
        static GridLength FromValueAndType(double value, GridUnitType type);
        static bool GetIsAbsolute(GridLength value);
        static bool GetIsAuto(GridLength value);
        static bool GetIsStar(GridLength value);
        static bool Equals(GridLength a, GridLength b);
    };
}
