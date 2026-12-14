// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.CornerRadiusToThicknessConverter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct CornerRadiusToThicknessConverter : generated::CornerRadiusToThicknessConverterT<CornerRadiusToThicknessConverter>
    {
        using TypeName = mux::runtime::TypeName;
        Object Convert(Object const& value, TypeName const&, Object const&, hstring const&)
        {
            using Kind = Primitives::CornerRadiusToThicknessConverterKind;
            auto r = unbox_value<Xaml::CornerRadius>(value);
            auto scale = Multiplier();
            Xaml::Thickness result{};
            switch (ConversionKind())
            {
            case Kind::FilterLeftAndRightFromTop: result = { r.TopLeft, 0, r.TopRight, 0 }; break;
            case Kind::FilterLeftAndRightFromBottom: result = { r.BottomLeft, 0, r.BottomRight, 0 }; break;
            case Kind::FilterTopAndBottomFromLeft: result = { 0, r.TopLeft, 0, r.BottomLeft }; break;
            case Kind::FilterTopAndBottomFromRight: result = { 0, r.TopRight, 0, r.BottomRight }; break;
            case Kind::FilterTopFromTopLeft: result.Top = r.TopLeft; break;
            case Kind::FilterTopFromTopRight: result.Top = r.TopRight; break;
            case Kind::FilterRightFromTopRight: result.Right = r.TopRight; break;
            case Kind::FilterRightFromBottomRight: result.Right = r.BottomRight; break;
            case Kind::FilterBottomFromBottomRight: result.Bottom = r.BottomRight; break;
            case Kind::FilterBottomFromBottomLeft: result.Bottom = r.BottomLeft; break;
            case Kind::FilterLeftFromBottomLeft: result.Left = r.BottomLeft; break;
            case Kind::FilterLeftFromTopLeft: result.Left = r.TopLeft; break;
            }
            return box_value(Xaml::Thickness{ result.Left * scale, result.Top * scale,
                result.Right * scale, result.Bottom * scale });
        }
        Object ConvertBack(Object const&, TypeName const&, Object const&, hstring const&)
        {
            // A one-way filter discards the other corners.
            throw hresult_not_implemented();
        }
    };
}
