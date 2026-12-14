// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ZoomSnapPointBase/ZoomSnapPointBase.mux.h"
#include "Controls.Primitives.RepeatedZoomSnapPoint.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct RepeatedZoomSnapPoint : RepeatedZoomSnapPointT<RepeatedZoomSnapPoint, ZoomSnapPointBase>
    {
        RepeatedZoomSnapPoint(double position, double step, double first, double last) :
            offset(position), interval(step), start(first), end(last)
        {
            validate(offset, interval, start, end);
        }

        double Offset() { return offset; }
        double Interval() { return interval; }
        double Start() { return start; }
        double End() { return end; }

    private:
        double offset, interval, start, end;
    };
}
