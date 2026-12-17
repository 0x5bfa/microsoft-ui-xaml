// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GridLengthHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    GridLength GridLengthHelper::Auto() { return { 1, GridUnitType::Auto }; }

    GridLength GridLengthHelper::FromPixels(double value) { return FromValueAndType(value, GridUnitType::Pixel); }

    GridLength GridLengthHelper::FromValueAndType(double value, GridUnitType type)
    {
            if (!(value >= 0) || !std::isfinite(value)) throw hresult_invalid_argument();
            if (type == GridUnitType::Auto) return Auto();
            if (type != GridUnitType::Pixel && type != GridUnitType::Star) throw hresult_invalid_argument();
            return { value, type };
        }

    bool GridLengthHelper::GetIsAbsolute(GridLength value) { return value.GridUnitType == GridUnitType::Pixel; }

    bool GridLengthHelper::GetIsAuto(GridLength value) { return value.GridUnitType == GridUnitType::Auto; }

    bool GridLengthHelper::GetIsStar(GridLength value) { return value.GridUnitType == GridUnitType::Star; }

    bool GridLengthHelper::Equals(GridLength a, GridLength b)
    {
            return a.GridUnitType == b.GridUnitType && (GetIsAuto(a) || a.Value == b.Value);
        }
}
