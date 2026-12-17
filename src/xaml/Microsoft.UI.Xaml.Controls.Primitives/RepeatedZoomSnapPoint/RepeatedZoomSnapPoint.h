// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ZoomSnapPointBase/ZoomSnapPointBase.h"
#include "Controls.Primitives.RepeatedZoomSnapPoint.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct RepeatedZoomSnapPoint : RepeatedZoomSnapPointT<RepeatedZoomSnapPoint, ZoomSnapPointBase>
    {
        RepeatedZoomSnapPoint(double position, double step, double first, double last);

        double Offset();
        double Interval();
        double Start();
        double End();

    private:
        double offset, interval, start, end;
    };
}
