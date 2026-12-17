// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "GridLengthHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct GridLengthHelper : GridLengthHelperT<GridLengthHelper>
    {
        static GridLength Auto() { return { 1, GridUnitType::Auto }; }
        static GridLength FromPixels(double value) { return FromValueAndType(value, GridUnitType::Pixel); }
        static GridLength FromValueAndType(double value, GridUnitType type)
        {
            if (!(value >= 0) || !std::isfinite(value)) throw hresult_invalid_argument();
            if (type == GridUnitType::Auto) return Auto();
            if (type != GridUnitType::Pixel && type != GridUnitType::Star) throw hresult_invalid_argument();
            return { value, type };
        }
        static bool GetIsAbsolute(GridLength value) { return value.GridUnitType == GridUnitType::Pixel; }
        static bool GetIsAuto(GridLength value) { return value.GridUnitType == GridUnitType::Auto; }
        static bool GetIsStar(GridLength value) { return value.GridUnitType == GridUnitType::Star; }
        static bool Equals(GridLength a, GridLength b)
        {
            return a.GridUnitType == b.GridUnitType && (GetIsAuto(a) || a.Value == b.Value);
        }
    };
}
