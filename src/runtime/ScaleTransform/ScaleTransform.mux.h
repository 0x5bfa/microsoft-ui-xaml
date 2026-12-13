// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.ScaleTransform.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct ScaleTransform : generated::ScaleTransformT<ScaleTransform>
    {
        static double DefaultScaleX() { return 1; }
        static double DefaultScaleY() { return 1; }
        Media::GeneralTransform InverseCore() override
        {
            if (!ScaleX() || !ScaleY()) return nullptr;
            Media::ScaleTransform inverse;
            inverse.CenterX(CenterX());
            inverse.CenterY(CenterY());
            inverse.ScaleX(1 / ScaleX());
            inverse.ScaleY(1 / ScaleY());
            return inverse;
        }
        bool TryTransformCore(Point const& value, Point& result) override
        {
            result = { float(CenterX() + ScaleX() * (value.X - CenterX())),
                float(CenterY() + ScaleY() * (value.Y - CenterY())) };
            return true;
        }
    };
}
