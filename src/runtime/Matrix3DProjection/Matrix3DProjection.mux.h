// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Matrix3DProjection.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct Matrix3DProjection : generated::Matrix3DProjectionT<Matrix3DProjection>
    {
        static Media::Media3D::Matrix3D DefaultProjectionMatrix() { return Media::Media3D::Matrix3DHelper::Identity(); }
    };
}
