// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Media3D.PerspectiveTransform3D.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Media3D::implementation
{
    struct PerspectiveTransform3D : generated::PerspectiveTransform3DT<PerspectiveTransform3D>
    {
        static double DefaultDepth() { return 1000; }
    };
}
