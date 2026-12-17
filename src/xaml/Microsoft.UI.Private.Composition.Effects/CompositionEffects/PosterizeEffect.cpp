// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "PosterizeEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    PosterizeEffect make_posterize() { return winrt::make<implementation::PosterizeEffect>(); }
}
