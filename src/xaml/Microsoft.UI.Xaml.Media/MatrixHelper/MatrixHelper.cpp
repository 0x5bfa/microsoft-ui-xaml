// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.MatrixHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    Matrix MatrixHelper::Identity() { return { 1, 0, 0, 1, 0, 0 }; }

    bool MatrixHelper::GetIsIdentity(Matrix const& value) { return value == Identity(); }

    Matrix MatrixHelper::FromElements(double m11, double m12, double m21, double m22, double dx, double dy)
    {
            return { m11, m12, m21, m22, dx, dy };
        }

    MatrixHelper::Point MatrixHelper::Transform(Matrix const& m, Point p)
    {
            return { float(m.M11 * p.X + m.M21 * p.Y + m.OffsetX), float(m.M12 * p.X + m.M22 * p.Y + m.OffsetY) };
        }
}
