// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "PointHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct PointHelper : PointHelperT<PointHelper>
    {
        static winrt::Windows::Foundation::Point FromCoordinates(float x, float y) { return { x, y }; }
    };
}
