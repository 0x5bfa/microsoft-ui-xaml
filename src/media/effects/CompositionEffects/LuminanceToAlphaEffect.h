// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.LuminanceToAlphaEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct LuminanceToAlphaEffect : EffectBase<LuminanceToAlphaEffect, LuminanceToAlphaEffectT, CLSID_D2D1LuminanceToAlpha, 1, 0>
    {
        EFFECT_SOURCE(Source, 0)
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
