// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.TileBrush.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/Transform/Transform.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct TileBrush : generated::TileBrushT<TileBrush>
    {
        static Media::AlignmentX DefaultAlignmentX() { return Media::AlignmentX::Center; }
        static Media::AlignmentY DefaultAlignmentY() { return Media::AlignmentY::Center; }
        static Media::Stretch DefaultStretch() { return Media::Stretch::Fill; }

        // Coordinates are local to the fill, including the absolute brush transform.
        mux::runtime::Affine mapping(float width, float height, float sourceWidth, float sourceHeight)
        {
            using Matrix = mux::runtime::Affine;
            if (!(width > 0 && height > 0 && sourceWidth > 0 && sourceHeight > 0))
                return Matrix::Scale(0.f, 0.f);

            auto sx = width / sourceWidth;
            auto sy = height / sourceHeight;
            switch (Stretch())
            {
            case Media::Stretch::None: sx = sy = 1; break;
            case Media::Stretch::Uniform: sx = sy = std::min(sx, sy); break;
            case Media::Stretch::UniformToFill: sx = sy = std::max(sx, sy); break;
            default: break;
            }
            auto dx = width - sx * sourceWidth;
            auto dy = height - sy * sourceHeight;
            switch (AlignmentX())
            {
            case Media::AlignmentX::Left: dx = 0; break;
            case Media::AlignmentX::Center: dx *= .5f; break;
            default: break;
            }
            switch (AlignmentY())
            {
            case Media::AlignmentY::Top: dy = 0; break;
            case Media::AlignmentY::Center: dy *= .5f; break;
            default: break;
            }

            Matrix result = Matrix::Scale(sx, sy) * Matrix::Translation(dx, dy);
            if (auto relative = RelativeTransform())
                result = result * Matrix::Scale(1.f / width, 1.f / height) *
                    get_self<implementation::Transform>(relative)->matrix() * Matrix::Scale(width, height);
            if (auto absolute = Transform())
                result = result * get_self<implementation::Transform>(absolute)->matrix();
            return result;
        }
    };
}
