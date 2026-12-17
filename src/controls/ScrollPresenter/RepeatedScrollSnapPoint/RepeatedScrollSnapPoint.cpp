// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.RepeatedScrollSnapPoint.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    RepeatedScrollSnapPoint::RepeatedScrollSnapPoint(double position, double step, double first, double last,
            ScrollSnapPointsAlignment origin) :
            offset(position), interval(step), start(first), end(last)
        {
            validate(offset, interval, start, end);
            alignment = origin;
        }

    double RepeatedScrollSnapPoint::Offset() { return offset; }

    double RepeatedScrollSnapPoint::Interval() { return interval; }

    double RepeatedScrollSnapPoint::Start() { return start; }

    double RepeatedScrollSnapPoint::End() { return end; }
}
