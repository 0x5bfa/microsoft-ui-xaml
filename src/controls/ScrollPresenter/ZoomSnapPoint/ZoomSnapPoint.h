// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "controls/ScrollPresenter/ZoomSnapPointBase/ZoomSnapPointBase.h"
#include "Controls.Primitives.ZoomSnapPoint.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ZoomSnapPoint : ZoomSnapPointT<ZoomSnapPoint, ZoomSnapPointBase>
    {
        explicit ZoomSnapPoint(double position);
        double Value();

    private:
        double value;
    };
}
