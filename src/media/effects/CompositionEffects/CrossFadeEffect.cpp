// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "CrossFadeEffect.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects
{
    CrossFadeEffect make_cross_fade() { return winrt::make<implementation::CrossFadeEffect>(); }
}
