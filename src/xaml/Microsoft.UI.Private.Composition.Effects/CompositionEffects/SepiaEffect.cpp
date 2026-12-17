// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "SepiaEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    SepiaEffect make_sepia() { return winrt::make<implementation::SepiaEffect>(); }
}
