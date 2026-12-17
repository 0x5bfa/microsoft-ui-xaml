// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "ColorMatrixEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    ColorMatrixEffect make_color_matrix() { return winrt::make<implementation::ColorMatrixEffect>(); }
}
