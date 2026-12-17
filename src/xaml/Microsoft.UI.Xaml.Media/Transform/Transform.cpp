// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media/CompositeTransform/CompositeTransform.h"
#include "xaml/Microsoft.UI.Xaml.Media/MatrixTransform/MatrixTransform.h"
#include "xaml/Microsoft.UI.Xaml.Media/ScaleTransform/ScaleTransform.h"
#include "xaml/Microsoft.UI.Xaml.Media/Transform/Transform.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    using mux::runtime::Affine;

    Media::MatrixTransform Transform::project(Affine const& value)
    {
        Media::MatrixTransform result;
        result.Matrix({ value._11, value._12, value._21, value._22, value._31, value._32 });
        return result;
    }

    Media::GeneralTransform Transform::InverseCore()
    {
        auto value = matrix();
        if (!value.Invert()) throw hresult_error(E_FAIL);
        return project(value);
    }

    bool Transform::TryTransformCore(Point const& point, Point& result)
    {
        auto value = matrix().TransformPoint({ point.X, point.Y });
        result = { value.x, value.y };
        return true;
    }

#define WINUI_XAML_TRANSFORM
#include "xaml/Microsoft.UI.Xaml.Media/MatrixTransform/MatrixTransform.cpp"
#undef WINUI_XAML_TRANSFORM

#define WINUI_XAML_TRANSFORM
#include "xaml/Microsoft.UI.Xaml.Media/ScaleTransform/ScaleTransform.cpp"
#undef WINUI_XAML_TRANSFORM

#define WINUI_XAML_TRANSFORM
#include "xaml/Microsoft.UI.Xaml.Media/CompositeTransform/CompositeTransform.cpp"
#undef WINUI_XAML_TRANSFORM

    Transform::Affine Transform::matrix() { return Affine::Identity(); }
}
