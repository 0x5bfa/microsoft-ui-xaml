// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ZoomSnapPointBase/ZoomSnapPointBase.mux.h"
#include "Controls.Primitives.ZoomSnapPoint.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ZoomSnapPoint : ZoomSnapPointT<ZoomSnapPoint, ZoomSnapPointBase>
    {
        explicit ZoomSnapPoint(double position) : value(position)
        {}
        double Value() { return value; }

    private:
        double value;
    };
}
