// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Geometry.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct Geometry : generated::GeometryT<Geometry>
    {
        using Rect = winrt::Windows::Foundation::Rect;
        static Media::Geometry Empty() { return Media::PathGeometry(); }
        static double StandardFlatteningTolerance() { return D2D1_DEFAULT_FLATTENING_TOLERANCE; }
        Rect Bounds();
    };
}
