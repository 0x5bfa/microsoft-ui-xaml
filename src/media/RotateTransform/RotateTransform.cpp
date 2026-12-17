// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.RotateTransform.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    RotateTransform::Affine RotateTransform::matrix() { return Affine::Rotation(float(Angle()), { float(CenterX()), float(CenterY()) }); }
}
