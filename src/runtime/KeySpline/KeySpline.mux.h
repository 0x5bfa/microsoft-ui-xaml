// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.KeySpline.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct KeySpline : generated::KeySplineT<KeySpline>
    {
        using Point = winrt::Windows::Foundation::Point;
        Point ControlPoint1() { return first; }
        Point ControlPoint2() { return second; }
        void ControlPoint1(Point const& value) { first = checked(value); }
        void ControlPoint2(Point const& value) { second = checked(value); }
        static Point checked(Point value)
        {
            if (!(value.X >= 0 && value.X <= 1 && value.Y >= 0 && value.Y <= 1)) throw hresult_error(E_FAIL);
            return value;
        }
        Point first{}, second{ 1, 1 };
        double progress(double time)
        {
            if (time <= 0 || time >= 1) return std::clamp(time, 0., 1.);
            auto a = ControlPoint1(), b = ControlPoint2();
            auto cubic = [](double t, double p, double q)
            {
                double u = 1 - t;
                return 3 * u * t * (u * p + t * q) + t * t * t;
            };
            double lo{}, hi = 1;
            for (int i = 0; i < 24; ++i)
            {
                double mid = (lo + hi) / 2;
                if (cubic(mid, a.X, b.X) < time) lo = mid;
                else hi = mid;
            }
            return cubic((lo + hi) / 2, a.Y, b.Y);
        }
    };
}
