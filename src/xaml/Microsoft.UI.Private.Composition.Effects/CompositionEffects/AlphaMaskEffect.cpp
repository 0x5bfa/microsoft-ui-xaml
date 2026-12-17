// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "AlphaMaskEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    AlphaMaskEffect make_alpha_mask() { return winrt::make<implementation::AlphaMaskEffect>(); }
}
