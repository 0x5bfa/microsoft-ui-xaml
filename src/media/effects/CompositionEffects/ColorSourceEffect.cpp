// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "ColorSourceEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    ColorSourceEffect make_color_source() { return winrt::make<implementation::ColorSourceEffect>(); }
}
