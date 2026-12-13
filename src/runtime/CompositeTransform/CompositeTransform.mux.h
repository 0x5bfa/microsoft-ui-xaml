// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.CompositeTransform.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct CompositeTransform : generated::CompositeTransformT<CompositeTransform>
    {
        static double DefaultScaleX() { return 1; }
        static double DefaultScaleY() { return 1; }
        Affine matrix() override;
    };
}
