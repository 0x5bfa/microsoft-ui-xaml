// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.RectangleGeometry.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct RectangleGeometry : generated::RectangleGeometryT<RectangleGeometry>
    {
        Geometry::Rect Bounds() override
        {
            if (auto transform = Transform()) return transform.TransformBounds(Rect());
            return Rect();
        }
    };
}
