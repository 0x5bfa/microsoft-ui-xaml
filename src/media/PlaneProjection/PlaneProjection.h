// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.PlaneProjection.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct PlaneProjection : generated::PlaneProjectionT<PlaneProjection>
    {
        static double DefaultCenterOfRotationX();
        static double DefaultCenterOfRotationY();
        static Media::Media3D::Matrix3D DefaultProjectionMatrix();
    };
}
