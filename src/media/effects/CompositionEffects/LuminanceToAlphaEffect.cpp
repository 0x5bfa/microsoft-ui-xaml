// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "LuminanceToAlphaEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    LuminanceToAlphaEffect make_luminance_to_alpha() { return winrt::make<implementation::LuminanceToAlphaEffect>(); }
}
