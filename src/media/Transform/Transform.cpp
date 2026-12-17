// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "media/CompositeTransform/CompositeTransform.h"
#include "media/MatrixTransform/MatrixTransform.h"
#include "media/ScaleTransform/ScaleTransform.h"
#include "media/Transform/Transform.h"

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
#include "media/MatrixTransform/MatrixTransform.cpp"
#undef WINUI_XAML_TRANSFORM

#define WINUI_XAML_TRANSFORM
#include "media/ScaleTransform/ScaleTransform.cpp"
#undef WINUI_XAML_TRANSFORM

#define WINUI_XAML_TRANSFORM
#include "media/CompositeTransform/CompositeTransform.cpp"
#undef WINUI_XAML_TRANSFORM

    Transform::Affine Transform::matrix() { return Affine::Identity(); }
}
