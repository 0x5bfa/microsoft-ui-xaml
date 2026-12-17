// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.CornerRadiusFilterConverter.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    double CornerRadiusFilterConverter::DefaultScale() { return 1.; }

    CornerRadiusFilterConverter::Object CornerRadiusFilterConverter::Convert(Object const& value, TypeName const&, Object const&, hstring const&)
    {
            auto radius = unbox_value<Xaml::CornerRadius>(value);
            if (auto scale = Scale(); !std::isnan(scale))
            {
                radius.TopLeft *= scale;
                radius.TopRight *= scale;
                radius.BottomLeft *= scale;
                radius.BottomRight *= scale;
            }
            using Kind = Primitives::CornerRadiusFilterKind;
            switch (Filter())
            {
            case Kind::Top: radius.BottomLeft = radius.BottomRight = 0; break;
            case Kind::Right: radius.TopLeft = radius.BottomLeft = 0; break;
            case Kind::Bottom: radius.TopLeft = radius.TopRight = 0; break;
            case Kind::Left: radius.TopRight = radius.BottomRight = 0; break;
            case Kind::TopLeftValue: return box_value(radius.TopLeft);
            case Kind::BottomRightValue: return box_value(radius.BottomRight);
            }
            return box_value(radius);
        }

    CornerRadiusFilterConverter::Object CornerRadiusFilterConverter::ConvertBack(Object const&, TypeName const&, Object const&, hstring const&)
    {
            throw hresult_not_implemented();
        }
}
