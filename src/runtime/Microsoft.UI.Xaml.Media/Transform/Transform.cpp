// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/CompositeTransform/CompositeTransform.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/MatrixTransform/MatrixTransform.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/ScaleTransform/ScaleTransform.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/Transform/Transform.mux.h"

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
        if (!value.Invert()) return nullptr;
        return project(value);
    }

    bool Transform::TryTransformCore(Point const& point, Point& result)
    {
        auto value = matrix().TransformPoint({ point.X, point.Y });
        result = { value.x, value.y };
        return true;
    }

    Affine MatrixTransform::matrix()
    {
        auto m = Matrix();
        return { float(m.M11), float(m.M12), float(m.M21), float(m.M22), float(m.OffsetX), float(m.OffsetY) };
    }

    Affine ScaleTransform::matrix()
    {
        return Affine::Scale(float(ScaleX()), float(ScaleY()), { float(CenterX()), float(CenterY()) });
    }

    Affine CompositeTransform::matrix()
    {
        D2D1_POINT_2F center{ float(CenterX()), float(CenterY()) };
        return Affine::Scale(float(ScaleX()), float(ScaleY()), center) *
            Affine::Skew(float(SkewX()), float(SkewY()), center) *
            Affine::Rotation(float(Rotation()), center) *
            Affine::Translation(float(TranslateX()), float(TranslateY()));
    }
}
