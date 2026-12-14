// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ScrollSnapPointBase/ScrollSnapPointBase.mux.h"
#include "Controls.Primitives.ScrollSnapPoint.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollSnapPoint : ScrollSnapPointT<ScrollSnapPoint, ScrollSnapPointBase>
    {
        explicit ScrollSnapPoint(double position, ScrollSnapPointsAlignment origin) : value(position)
        { alignment = origin; }
        double Value() { return value; }

    private:
        double value;
    };
}
