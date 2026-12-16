// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.TranslateTransform.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct TranslateTransform : generated::TranslateTransformT<TranslateTransform>
    {
        Affine matrix() override { return Affine::Translation(float(X()), float(Y())); }
    };
}
