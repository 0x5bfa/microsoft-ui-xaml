// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media.Media3D/Matrix3DHelper/Matrix3DHelper.h"
#include <bit>

namespace winrt::Microsoft::UI::Xaml::Media::Media3D::implementation
{
    Matrix3D Matrix3DHelper::Multiply(Matrix3D const& left, Matrix3D const& right)
    {
        using Rows = std::array<std::array<double, 4>, 4>;
        auto a = std::bit_cast<Rows>(left);
        auto b = std::bit_cast<Rows>(right);
        Rows product{};
        for (size_t i = 0; i < 4; ++i)
            for (size_t j = 0; j < 4; ++j)
                for (size_t k = 0; k < 4; ++k) product[i][j] += a[i][k] * b[k][j];
        return std::bit_cast<Matrix3D>(product);
    }

    double Matrix3DHelper::GetDeterminant(Matrix3D const& target)
    {

        if (Matrix3DHelper::IsAffine(target))
        {
            return Matrix3DHelper::GetNormalizedAffineDeterminant(target);
        }

        // NOTE: The beginning of this code is duplicated between
        //       the Invert and GetDeterminant methods.

        // compute all six 2x2 determinants of 2nd two columns
        double y01 = target.M13 * target.M24 - target.M23 * target.M14;
        double y02 = target.M13 * target.M34 - target.M33 * target.M14;
        double y03 = target.M13 * target.M44 - target.OffsetZ * target.M14;
        double y12 = target.M23 * target.M34 - target.M33 * target.M24;
        double y13 = target.M23 * target.M44 - target.OffsetZ * target.M24;
        double y23 = target.M33 * target.M44 - target.OffsetZ * target.M34;

        // Compute 3x3 cofactors for 1st the column
        double z30 = target.M22 * y02 - target.M32 * y01 - target.M12 * y12;
        double z20 = target.M12 * y13 - target.M22 * y03 + target.OffsetY * y01;
        double z10 = target.M32 * y03 - target.OffsetY * y02 - target.M12 * y23;
        double z00 = target.M22 * y23 - target.M32 * y13 + target.OffsetY * y12;

        return target.OffsetX * z30 + target.M31 * z20 + target.M21 * z10 + target.M11 * z00;
    }

    double Matrix3DHelper::GetNormalizedAffineDeterminant(Matrix3D const& target)
    {

        // NOTE: The beginning of this code is duplicated between
        //       GetNormalizedAffineDeterminant() and NormalizedAffineInvert()

        double z20 = target.M12 * target.M23 - target.M22 * target.M13;
        double z10 = target.M32 * target.M13 - target.M12 * target.M33;
        double z00 = target.M22 * target.M33 - target.M32 * target.M23;

        return target.M31 * z20 + target.M21 * z10 + target.M11 * z00;
    }

    bool Matrix3DHelper::InvertCore(Matrix3D const& target, Matrix3D& result)
    {
        if (Matrix3DHelper::IsAffine(target))
        {
            return Matrix3DHelper::NormalizedAffineInvert(target, result);
        }

        // NOTE: The beginning of this code is duplicated between
        //       the Invert and GetDeterminant methods.

        // compute all six 2x2 determinants of 2nd two columns
        double y01 = target.M13 * target.M24 - target.M23 * target.M14;
        double y02 = target.M13 * target.M34 - target.M33 * target.M14;
        double y03 = target.M13 * target.M44 - target.OffsetZ * target.M14;
        double y12 = target.M23 * target.M34 - target.M33 * target.M24;
        double y13 = target.M23 * target.M44 - target.OffsetZ * target.M24;
        double y23 = target.M33 * target.M44 - target.OffsetZ * target.M34;

        // Compute 3x3 cofactors for 1st the column
        double z30 = target.M22 * y02 - target.M32 * y01 - target.M12 * y12;
        double z20 = target.M12 * y13 - target.M22 * y03 + target.OffsetY * y01;
        double z10 = target.M32 * y03 - target.OffsetY * y02 - target.M12 * y23;
        double z00 = target.M22 * y23 - target.M32 * y13 + target.OffsetY * y12;

        // Compute 4x4 determinant
        double det = target.OffsetX * z30 + target.M31 * z20 + target.M21 * z10 + target.M11 * z00;

        // If Determinant is computed using a different method then Inverse can throw
        // NotInvertable when HasInverse is true.  (Windows OS #901174)
        //
        // The strange logic below is equivalent to "det == Determinant", but NaN safe.

        if (is_zero(det))
        {
            return false;
        }

        // Compute 3x3 cofactors for the 2nd column
        double z31 = target.M11 * y12 - target.M21 * y02 + target.M31 * y01;
        double z21 = target.M21 * y03 - target.OffsetX * y01 - target.M11 * y13;
        double z11 = target.M11 * y23 - target.M31 * y03 + target.OffsetX * y02;
        double z01 = target.M31 * y13 - target.OffsetX * y12 - target.M21 * y23;

        // Compute all six 2x2 determinants of 1st two columns
        y01 = target.M11 * target.M22 - target.M21 * target.M12;
        y02 = target.M11 * target.M32 - target.M31 * target.M12;
        y03 = target.M11 * target.OffsetY - target.OffsetX * target.M12;
        y12 = target.M21 * target.M32 - target.M31 * target.M22;
        y13 = target.M21 * target.OffsetY - target.OffsetX * target.M22;
        y23 = target.M31 * target.OffsetY - target.OffsetX * target.M32;

        // Compute all 3x3 cofactors for 2nd two columns
        double z33 = target.M13 * y12 - target.M23 * y02 + target.M33 * y01;
        double z23 = target.M23 * y03 - target.OffsetZ * y01 - target.M13 * y13;
        double z13 = target.M13 * y23 - target.M33 * y03 + target.OffsetZ * y02;
        double z03 = target.M33 * y13 - target.OffsetZ * y12 - target.M23 * y23;
        double z32 = target.M24 * y02 - target.M34 * y01 - target.M14 * y12;
        double z22 = target.M14 * y13 - target.M24 * y03 + target.M44 * y01;
        double z12 = target.M34 * y03 - target.M44 * y02 - target.M14 * y23;
        double z02 = target.M24 * y23 - target.M34 * y13 + target.M44 * y12;

        double rcp = 1.0 / det;

        // Multiply all 3x3 cofactors by reciprocal & transpose
        result.M11 = z00 * rcp;
        result.M12 = z10 * rcp;
        result.M13 = z20 * rcp;
        result.M14 = z30 * rcp;

        result.M21 = z01 * rcp;
        result.M22 = z11 * rcp;
        result.M23 = z21 * rcp;
        result.M24 = z31 * rcp;

        result.M31 = z02 * rcp;
        result.M32 = z12 * rcp;
        result.M33 = z22 * rcp;
        result.M34 = z32 * rcp;

        result.OffsetX = z03 * rcp;
        result.OffsetY = z13 * rcp;
        result.OffsetZ = z23 * rcp;

        result.M44 = z33 * rcp;

        return true;
    }

    bool Matrix3DHelper::IsAffine(Matrix3D const& target)
    {
        return (target.M14 == 0.0 && target.M24 == 0.0 && target.M34 == 0.0 && target.M44 == 1.0);
    }

    bool Matrix3DHelper::NormalizedAffineInvert(Matrix3D const& target, Matrix3D& result)
    {

        // NOTE: The beginning of this code is duplicated between
        //       GetNormalizedAffineDeterminant() and NormalizedAffineInvert()

        double z20 = target.M12 * target.M23 - target.M22 * target.M13;
        double z10 = target.M32 * target.M13 - target.M12 * target.M33;
        double z00 = target.M22 * target.M33 - target.M32 * target.M23;
        double det = target.M31 * z20 + target.M21 * z10 + target.M11 * z00;

        // Fancy logic here avoids using equality with possible nan values.

        if (is_zero(det))
        {
            return false;
        }

        // Compute 3x3 non-zero cofactors for the 2nd column
        double z21 = target.M21 * target.M13 - target.M11 * target.M23;
        double z11 = target.M11 * target.M33 - target.M31 * target.M13;
        double z01 = target.M31 * target.M23 - target.M21 * target.M33;

        // Compute all six 2x2 determinants of 1st two columns
        double y01 = target.M11 * target.M22 - target.M21 * target.M12;
        double y02 = target.M11 * target.M32 - target.M31 * target.M12;
        double y03 = target.M11 * target.OffsetY - target.OffsetX * target.M12;
        double y12 = target.M21 * target.M32 - target.M31 * target.M22;
        double y13 = target.M21 * target.OffsetY - target.OffsetX * target.M22;
        double y23 = target.M31 * target.OffsetY - target.OffsetX * target.M32;

        // Compute all non-zero and non-one 3x3 cofactors for 2nd
        // two columns
        double z23 = target.M23 * y03 - target.OffsetZ * y01 - target.M13 * y13;
        double z13 = target.M13 * y23 - target.M33 * y03 + target.OffsetZ * y02;
        double z03 = target.M33 * y13 - target.OffsetZ * y12 - target.M23 * y23;
        double z22 = y01;
        double z12 = -y02;
        double z02 = y12;

        double rcp = 1.0 / det;

        // Multiply all 3x3 cofactors by reciprocal & transpose
        result.M11 = z00 * rcp;
        result.M12 = z10 * rcp;
        result.M13 = z20 * rcp;

        result.M21 = z01 * rcp;
        result.M22 = z11 * rcp;
        result.M23 = z21 * rcp;

        result.M31 = z02 * rcp;
        result.M32 = z12 * rcp;
        result.M33 = z22 * rcp;

        result.OffsetX = z03 * rcp;
        result.OffsetY = z13 * rcp;
        result.OffsetZ = z23 * rcp;

        result.M14 = 0.0;
        result.M24 = 0.0;
        result.M34 = 0.0;

        result.M44 = 1.0;

        return true;
    }

    Matrix3D Matrix3DHelper::Identity() { return { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }; }

    bool Matrix3DHelper::GetIsIdentity(Matrix3D const& value) { return value == Identity(); }

    Matrix3D Matrix3DHelper::FromElements(double m11, double m12, double m13, double m14,
            double m21, double m22, double m23, double m24, double m31, double m32, double m33, double m34,
            double dx, double dy, double dz, double m44)
    {
        return { m11, m12, m13, m14, m21, m22, m23, m24, m31, m32, m33, m34, dx, dy, dz, m44 };
    }

    bool Matrix3DHelper::GetHasInverse(Matrix3D const& value) { return !is_zero(GetDeterminant(value)); }

    Matrix3D Matrix3DHelper::Invert(Matrix3D const& value)
    {
        Matrix3D result{};
        if (!InvertCore(value, result)) throw hresult_error(E_FAIL);
        return result;
    }

    bool Matrix3DHelper::is_zero(double value) { return std::abs(value) < 10.0 * 1.1102230246251567e-016; }
}
