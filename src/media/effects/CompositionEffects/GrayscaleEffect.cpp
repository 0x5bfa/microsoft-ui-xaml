// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "GrayscaleEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    GrayscaleEffect make_grayscale() { return winrt::make<implementation::GrayscaleEffect>(); }
}
