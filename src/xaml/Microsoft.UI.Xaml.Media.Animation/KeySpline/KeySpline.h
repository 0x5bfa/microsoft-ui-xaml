// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.KeySpline.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct KeySpline : generated::KeySplineT<KeySpline>
    {
        using Point = winrt::Windows::Foundation::Point;
        Point ControlPoint1();
        Point ControlPoint2();
        void ControlPoint1(Point const& value);
        void ControlPoint2(Point const& value);
        static Point checked(Point value);
        Point first{}, second{ 1, 1 };
        double progress(double time);
    };
}
