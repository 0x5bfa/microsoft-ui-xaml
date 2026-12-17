// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.MatrixHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct MatrixHelper : MatrixHelperT<MatrixHelper>
    {
        using Point = winrt::Windows::Foundation::Point;
        static Matrix Identity();
        static bool GetIsIdentity(Matrix const& value);
        static Matrix FromElements(double m11, double m12, double m21, double m22, double dx, double dy);
        static Point Transform(Matrix const& m, Point p);
    };
}
