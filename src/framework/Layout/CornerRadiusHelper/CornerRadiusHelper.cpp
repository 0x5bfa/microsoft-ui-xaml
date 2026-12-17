// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "CornerRadiusHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::CornerRadius CornerRadiusHelper::FromRadii(double tl, double tr, double br, double bl)
    {
            if (!(tl >= 0 && tr >= 0 && br >= 0 && bl >= 0)) throw hresult_invalid_argument();
            return { tl, tr, br, bl };
        }

    Xaml::CornerRadius CornerRadiusHelper::FromUniformRadius(double radius) { return FromRadii(radius, radius, radius, radius); }
}
