// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Media3D.Matrix3DHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Media3D::implementation
{
    struct Matrix3DHelper : Matrix3DHelperT<Matrix3DHelper>
    {
        static Matrix3D Identity() { return { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }; }
        static bool GetIsIdentity(Matrix3D const& value) { return value == Identity(); }
        static Matrix3D FromElements(double m11, double m12, double m13, double m14,
            double m21, double m22, double m23, double m24, double m31, double m32, double m33, double m34,
            double dx, double dy, double dz, double m44)
        {
            return { m11, m12, m13, m14, m21, m22, m23, m24, m31, m32, m33, m34, dx, dy, dz, m44 };
        }
        static Matrix3D Multiply(Matrix3D const&, Matrix3D const&);
        static bool GetHasInverse(Matrix3D const& value) { return !is_zero(GetDeterminant(value)); }
        static Matrix3D Invert(Matrix3D const& value)
        {
            Matrix3D result{};
            if (!InvertCore(value, result)) throw hresult_error(E_FAIL);
            return result;
        }
    private:
        static bool is_zero(double value) { return std::abs(value) < 10.0 * 1.1102230246251567e-016; }
        static double GetDeterminant(Matrix3D const&);
        static double GetNormalizedAffineDeterminant(Matrix3D const&);
        static bool IsAffine(Matrix3D const&);
        static bool InvertCore(Matrix3D const&, Matrix3D&);
        static bool NormalizedAffineInvert(Matrix3D const&, Matrix3D&);
    };
}
