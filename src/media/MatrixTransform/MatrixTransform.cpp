// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TRANSFORM)
    Affine MatrixTransform::matrix()
    {
        auto m = Matrix();
        return { float(m.M11), float(m.M12), float(m.M21), float(m.M22), float(m.OffsetX), float(m.OffsetY) };
    }
#else
#include "Media.MatrixTransform.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    Media::Matrix MatrixTransform::DefaultMatrix() { return { 1, 0, 0, 1, 0, 0 }; }
}
#endif
