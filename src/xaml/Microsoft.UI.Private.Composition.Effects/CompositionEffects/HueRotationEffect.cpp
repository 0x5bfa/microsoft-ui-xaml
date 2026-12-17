// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "HueRotationEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    HueRotationEffect make_hue_rotation() { return winrt::make<implementation::HueRotationEffect>(); }
}
