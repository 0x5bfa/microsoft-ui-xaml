// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "PremultiplyEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    PremultiplyEffect make_premultiply() { return winrt::make<implementation::PremultiplyEffect>(); }
}
