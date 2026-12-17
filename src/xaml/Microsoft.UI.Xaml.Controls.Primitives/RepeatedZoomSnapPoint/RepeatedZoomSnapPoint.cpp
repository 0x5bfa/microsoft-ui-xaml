// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.RepeatedZoomSnapPoint.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    RepeatedZoomSnapPoint::RepeatedZoomSnapPoint(double position, double step, double first, double last) :
            offset(position), interval(step), start(first), end(last)
        {
            validate(offset, interval, start, end);
        }

    double RepeatedZoomSnapPoint::Offset() { return offset; }

    double RepeatedZoomSnapPoint::Interval() { return interval; }

    double RepeatedZoomSnapPoint::Start() { return start; }

    double RepeatedZoomSnapPoint::End() { return end; }
}
