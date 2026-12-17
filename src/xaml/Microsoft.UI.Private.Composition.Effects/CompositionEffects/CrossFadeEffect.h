// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectBase.h"
#include "Microsoft.UI.Private.Composition.Effects.CrossFadeEffect.g.h"
#include "EffectProperties.h"

namespace winrt::Microsoft::UI::Private::Composition::Effects::implementation
{
    struct CrossFadeEffect : EffectBase<CrossFadeEffect, CrossFadeEffectT, CLSID_D2D1CrossFade, 2, 1>
    {
        EFFECT_SOURCE(Source1, 0)
        EFFECT_SOURCE(Source2, 1)
        EFFECT_PROPERTY(Weight, float, 0.5f, value >= 0.0f && value <= 1.0f)

        static constexpr NamedProperty mappings[]{
            EFFECT_MAP(Weight, D2D1_CROSSFADE_PROP_WEIGHT, DIRECT),
        };
    };
}

#undef EFFECT_MAP
#undef EFFECT_READ
#undef EFFECT_PROPERTY
#undef EFFECT_SOURCE
