// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Shape.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Shape : generated::ShapeT<Shape>
    {
        static double DefaultStrokeThickness() { return 1.; }
        static Media::Stretch DefaultStretch() { return Media::Stretch::Fill; }
    };
}
