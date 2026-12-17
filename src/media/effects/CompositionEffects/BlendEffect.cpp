// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "BlendEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    BlendEffect make_blend() { return winrt::make<implementation::BlendEffect>(); }
}
