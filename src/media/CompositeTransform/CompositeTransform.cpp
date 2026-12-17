// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TRANSFORM)
    Affine CompositeTransform::matrix()
    {
        D2D1_POINT_2F center{ float(CenterX()), float(CenterY()) };
        return Affine::Scale(float(ScaleX()), float(ScaleY()), center) *
            Affine::Skew(float(SkewX()), float(SkewY()), center) *
            Affine::Rotation(float(Rotation()), center) *
            Affine::Translation(float(TranslateX()), float(TranslateY()));
    }
#else
#include "Media.CompositeTransform.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    double CompositeTransform::DefaultScaleX() { return 1; }

    double CompositeTransform::DefaultScaleY() { return 1; }
}
#endif
