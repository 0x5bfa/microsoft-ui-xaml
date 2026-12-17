// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.MatrixHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct MatrixHelper : MatrixHelperT<MatrixHelper>
    {
        using Point = winrt::Windows::Foundation::Point;
        static Matrix Identity() { return { 1, 0, 0, 1, 0, 0 }; }
        static bool GetIsIdentity(Matrix const& value) { return value == Identity(); }
        static Matrix FromElements(double m11, double m12, double m21, double m22, double dx, double dy)
        {
            return { m11, m12, m21, m22, dx, dy };
        }
        static Point Transform(Matrix const& m, Point p)
        {
            return { float(m.M11 * p.X + m.M21 * p.Y + m.OffsetX), float(m.M12 * p.X + m.M22 * p.Y + m.OffsetY) };
        }
    };
}
