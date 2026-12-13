// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.PlaneProjection.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct PlaneProjection : generated::PlaneProjectionT<PlaneProjection>
    {
        static double DefaultCenterOfRotationX() { return .5; }
        static double DefaultCenterOfRotationY() { return .5; }
        static Media::Media3D::Matrix3D DefaultProjectionMatrix() { return Media::Media3D::Matrix3DHelper::Identity(); }
    };
}
