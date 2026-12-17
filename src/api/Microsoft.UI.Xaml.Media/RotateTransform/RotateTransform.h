// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.RotateTransform.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct RotateTransform : generated::RotateTransformT<RotateTransform>
    {
        Affine matrix() override { return Affine::Rotation(float(Angle()), { float(CenterX()), float(CenterY()) }); }
    };
}
