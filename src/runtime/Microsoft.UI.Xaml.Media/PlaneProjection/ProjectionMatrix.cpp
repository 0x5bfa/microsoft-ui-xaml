// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/PlaneProjection/PlaneProjection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/PlaneProjection/ProjectionMatrix.h"

namespace mux::runtime
{
    namespace numerics = winrt::Windows::Foundation::Numerics;
    namespace media3d = xaml::Media::Media3D;

    static numerics::float4x4 projection_value(media3d::Matrix3D const& m)
    {
        return { float(m.M11), float(m.M12), float(m.M13), float(m.M14),
            float(m.M21), float(m.M22), float(m.M23), float(m.M24),
            float(m.M31), float(m.M32), float(m.M33), float(m.M34),
            float(m.OffsetX), float(m.OffsetY), float(m.OffsetZ), float(m.M44) };
    }

    static numerics::float4x4 translation(double x, double y, double z)
    {
        return { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, float(x), float(y), float(z), 1 };
    }

    static numerics::float4x4 rotations(double x, double y, double z)
    {
        constexpr double radians = 3.14159265358979323846 / 180;
        float cx = float(std::cos(x * radians)), sx = float(std::sin(x * radians));
        float cy = float(std::cos(y * radians)), sy = float(std::sin(y * radians));
        float cz = float(std::cos(z * radians)), sz = float(std::sin(z * radians));
        using Matrix = numerics::float4x4;
        return Matrix{ 1, 0, 0, 0, 0, cx, -sx, 0, 0, sx, cx, 0, 0, 0, 0, 1 } *
            Matrix{ cy, 0, sy, 0, 0, 1, 0, 0, -sy, 0, cy, 0, 0, 0, 0, 1 } *
            Matrix{ cz, -sz, 0, 0, sz, cz, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    }

    static numerics::float4x4 perspective(double x, double y, double depth)
    {
        auto value = numerics::float4x4::identity();
        if (depth != 0)
        {
            value.m31 = float(-x / depth);
            value.m32 = float(-y / depth);
            value.m34 = float(-1 / depth);
        }
        return value;
    }

    numerics::float4x4 element_matrix(xaml::UIElement const& element, float width, float height)
    {
        auto result = element.TransformMatrix();
        auto transform = element.Transform3D();
        if (auto composite = transform.try_as<media3d::CompositeTransform3D>())
        {
            auto x = composite.CenterX(), y = composite.CenterY(), z = composite.CenterZ();
            result = result * translation(-x, -y, -z) *
                numerics::float4x4{ float(composite.ScaleX()), 0, 0, 0, 0, float(composite.ScaleY()), 0, 0,
                    0, 0, float(composite.ScaleZ()), 0, 0, 0, 0, 1 } *
                rotations(composite.RotationX(), composite.RotationY(), composite.RotationZ()) *
                translation(x + composite.TranslateX(), y + composite.TranslateY(), z + composite.TranslateZ());
        }
        else if (auto projection = transform.try_as<media3d::PerspectiveTransform3D>())
        {
            result = result * perspective(width * .5 + projection.OffsetX(), height * .5 + projection.OffsetY(), projection.Depth());
        }

        auto projection = element.Projection();
        if (auto plane = projection.try_as<xaml::Media::PlaneProjection>())
        {
            auto x = plane.CenterOfRotationX() * width, y = plane.CenterOfRotationY() * height, z = plane.CenterOfRotationZ();
            auto m = translation(plane.LocalOffsetX() - x, plane.LocalOffsetY() - y, plane.LocalOffsetZ() - z) *
                rotations(plane.RotationX(), plane.RotationY(), plane.RotationZ()) *
                translation(x + plane.GlobalOffsetX(), y + plane.GlobalOffsetY(), z + plane.GlobalOffsetZ()) *
                perspective(width * .5, height * .5, 1000);
            using Plane = xaml::Media::implementation::PlaneProjection;
            media3d::Matrix3D value{ m.m11, m.m12, m.m13, m.m14, m.m21, m.m22, m.m23, m.m24,
                m.m31, m.m32, m.m33, m.m34, m.m41, m.m42, m.m43, m.m44 };
            if (value != plane.ProjectionMatrix())
                winrt::get_self<Plane>(plane)->update(Plane::ProjectionMatrixDescriptor,
                    Plane::Source::Inherited, winrt::box_value(value));
            result = result * m;
        }
        else if (auto matrix = projection.try_as<xaml::Media::Matrix3DProjection>())
            result = result * projection_value(matrix.ProjectionMatrix());
        return result;
    }
}
