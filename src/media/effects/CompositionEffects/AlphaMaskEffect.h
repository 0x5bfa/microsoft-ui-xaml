// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.AlphaMaskEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct AlphaMaskEffect : EffectBase<AlphaMaskEffect, AlphaMaskEffectT, CLSID_D2D1AlphaMask, 2, 0>
    {
        EFFECT_SOURCE(Source, 0)
        EFFECT_SOURCE(Mask, 1)
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
