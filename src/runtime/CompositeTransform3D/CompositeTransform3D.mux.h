// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Media3D.CompositeTransform3D.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Media3D::implementation
{
    struct CompositeTransform3D : generated::CompositeTransform3DT<CompositeTransform3D>
    {
        static double DefaultScaleX() { return 1; }
        static double DefaultScaleY() { return 1; }
        static double DefaultScaleZ() { return 1; }
    };
}
