// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.MatrixTransform.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct MatrixTransform : generated::MatrixTransformT<MatrixTransform>
    {
        static Media::Matrix DefaultMatrix();
        Affine matrix() override;
    };
}
