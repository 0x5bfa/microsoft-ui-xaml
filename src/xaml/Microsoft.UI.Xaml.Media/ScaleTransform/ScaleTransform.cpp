// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TRANSFORM)
    Affine ScaleTransform::matrix()
    {
        return Affine::Scale(float(ScaleX()), float(ScaleY()), { float(CenterX()), float(CenterY()) });
    }
#else
#include "Media.ScaleTransform.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    double ScaleTransform::DefaultScaleX() { return 1; }

    double ScaleTransform::DefaultScaleY() { return 1; }
}
#endif
