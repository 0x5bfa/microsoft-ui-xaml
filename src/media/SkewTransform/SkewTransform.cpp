// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.SkewTransform.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    SkewTransform::Affine SkewTransform::matrix() { return Affine::Skew(float(AngleX()), float(AngleY()), { float(CenterX()), float(CenterY()) }); }
}
