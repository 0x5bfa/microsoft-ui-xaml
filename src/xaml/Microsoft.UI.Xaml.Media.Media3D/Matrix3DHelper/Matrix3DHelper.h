// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Media3D.Matrix3DHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Media3D::implementation
{
    struct Matrix3DHelper : Matrix3DHelperT<Matrix3DHelper>
    {
        static Matrix3D Identity();
        static bool GetIsIdentity(Matrix3D const& value);
        static Matrix3D FromElements(double m11, double m12, double m13, double m14,
            double m21, double m22, double m23, double m24, double m31, double m32, double m33, double m34,
            double dx, double dy, double dz, double m44);
        static Matrix3D Multiply(Matrix3D const&, Matrix3D const&);
        static bool GetHasInverse(Matrix3D const& value);
        static Matrix3D Invert(Matrix3D const& value);
    private:
        static bool is_zero(double value);
        static double GetDeterminant(Matrix3D const&);
        static double GetNormalizedAffineDeterminant(Matrix3D const&);
        static bool IsAffine(Matrix3D const&);
        static bool InvertCore(Matrix3D const&, Matrix3D&);
        static bool NormalizedAffineInvert(Matrix3D const&, Matrix3D&);
    };
}
