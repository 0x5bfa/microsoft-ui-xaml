// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Matrix3DProjection.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    Media::Media3D::Matrix3D Matrix3DProjection::DefaultProjectionMatrix() { return Media::Media3D::Matrix3DHelper::Identity(); }
}
