// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.PlaneProjection.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    double PlaneProjection::DefaultCenterOfRotationX() { return .5; }

    double PlaneProjection::DefaultCenterOfRotationY() { return .5; }

    Media::Media3D::Matrix3D PlaneProjection::DefaultProjectionMatrix() { return Media::Media3D::Matrix3DHelper::Identity(); }
}
