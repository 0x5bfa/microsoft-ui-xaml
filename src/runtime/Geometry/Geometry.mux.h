// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Geometry.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct Geometry : generated::GeometryT<Geometry>
    {
        using Rect = winrt::Windows::Foundation::Rect;
        static Media::Geometry Empty() { return Media::RectangleGeometry(); }
        static double StandardFlatteningTolerance() { return .25; }
        virtual Rect Bounds() { return {}; }
    };
}
