// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.SkewTransform.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct SkewTransform : generated::SkewTransformT<SkewTransform>
    {
        Affine matrix() override { return Affine::Skew(float(AngleX()), float(AngleY()), { float(CenterX()), float(CenterY()) }); }
    };
}
